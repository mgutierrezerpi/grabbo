require "test_helper"

class AuthTest < ActionDispatch::IntegrationTest
  JSON_HEADERS = { "Content-Type" => "application/json", "Accept" => "application/json" }.freeze

  def json_post(path, body, extra_headers = {})
    post path, params: body.to_json, headers: JSON_HEADERS.merge(extra_headers)
  end

  def json_patch(path, body, extra_headers = {})
    patch path, params: body.to_json, headers: JSON_HEADERS.merge(extra_headers)
  end

  test "POST /login_codes issues a code for an existing user" do
    assert_difference -> { LoginCode.count }, 1 do
      assert_enqueued_emails 1 do
        json_post "/api/v1/login_codes", user: { email: "user@example.com" }
      end
    end
    assert_response :accepted
    assert_schema_conform(202)
  end

  test "POST /login_codes creates a passwordless user when none exists" do
    assert_difference -> { User.count }, 1 do
      assert_difference -> { LoginCode.count }, 1 do
        json_post "/api/v1/login_codes", user: { email: "newcomer@example.com", name: "Newcomer" }
      end
    end
    assert_response :accepted
    assert_equal "Newcomer", User.find_by(email: "newcomer@example.com").name
  end

  test "POST /login_codes rejects invalid email" do
    json_post "/api/v1/login_codes", user: { email: "not-an-email" }
    assert_response :unprocessable_entity
    assert_schema_conform(422)
  end

  test "POST /login_codes rejects missing user param" do
    json_post "/api/v1/login_codes", {}
    assert_response :bad_request
    body = JSON.parse(response.body)
    assert_equal "Missing Parameter", body.dig("errors", 0, "title")
  end

  test "POST /sessions verifies a valid code and mints a JWT" do
    code = login_codes(:active)
    json_post "/api/v1/sessions", user: { email: code.user.email, code: code.code }
    assert_response :ok
    assert_schema_conform(200)
    assert response.headers["Authorization"].to_s.start_with?("Bearer ")
    assert code.reload.consumed?
  end

  test "POST /sessions rejects an expired code" do
    code = login_codes(:expired)
    json_post "/api/v1/sessions", user: { email: code.user.email, code: code.code }
    assert_response :unauthorized
    assert_schema_conform(401)
  end

  test "POST /sessions rejects an already-consumed code" do
    code = login_codes(:consumed)
    json_post "/api/v1/sessions", user: { email: code.user.email, code: code.code }
    assert_response :unauthorized
  end

  test "POST /sessions rejects an unknown email" do
    json_post "/api/v1/sessions", user: { email: "ghost@example.com", code: "123456" }
    assert_response :unauthorized
  end

  test "me requires a JWT" do
    get "/api/v1/me"
    assert_response :unauthorized
    assert_schema_conform(401)
  end

  test "me returns current user when authorized" do
    token = login_as(users(:user))
    get "/api/v1/me", headers: { "Authorization" => token }
    assert_response :ok
    assert_schema_conform(200)
    body = JSON.parse(response.body)
    assert_equal "user@example.com", body.dig("data", "attributes", "email")
  end

  test "patch me updates profile fields" do
    token = login_as(users(:user))
    json_patch "/api/v1/me", { user: { name: "Updated" } }, { "Authorization" => token }
    assert_response :ok
    assert_schema_conform(200)
    body = JSON.parse(response.body)
    assert_equal "Updated", body.dig("data", "attributes", "name")
  end

  test "patch me surfaces validation errors" do
    token = login_as(users(:user))
    json_patch "/api/v1/me", { user: { name: "" } }, { "Authorization" => token }
    json_patch "/api/v1/me", { user: { name: "Updated" } }, { "Authorization" => token }
    # Force a validation failure on update by invalidating the email directly
    users(:user).update_column(:email, "")
    json_patch "/api/v1/me", { user: { name: "Another" } }, { "Authorization" => token }
    assert_response :unprocessable_entity
  end

  test "logout revokes the token" do
    token = login_as(users(:user))
    delete "/api/v1/sessions", headers: { "Authorization" => token }
    assert_response :no_content
    assert_schema_conform(204)
    get "/api/v1/me", headers: { "Authorization" => token }
    assert_response :unauthorized
  end

  private

  def login_as(user)
    code = LoginCode.issue!(user: user)
    json_post "/api/v1/sessions", user: { email: user.email, code: code.code }
    response.headers["Authorization"]
  end
end
