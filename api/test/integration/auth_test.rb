require "test_helper"

class AuthTest < ActionDispatch::IntegrationTest
  JSON_HEADERS = { "Content-Type" => "application/json", "Accept" => "application/json" }.freeze

  def json_post(path, body, extra_headers = {})
    post path, params: body.to_json, headers: JSON_HEADERS.merge(extra_headers)
  end

  def json_patch(path, body, extra_headers = {})
    patch path, params: body.to_json, headers: JSON_HEADERS.merge(extra_headers)
  end

  test "POST /users creates a user, signs them in, and returns a JWT" do
    assert_difference -> { User.count }, 1 do
      json_post "/api/v1/users",
                user: { email: "new@example.com", password: "password123", name: "New User" }
    end
    assert_response :created
    assert_schema_conform(201)
    assert response.headers["Authorization"].to_s.start_with?("Bearer ")
    body = JSON.parse(response.body)
    assert_equal "new@example.com", body.dig("data", "attributes", "email")
    assert_equal "New User", body.dig("data", "attributes", "name")
  end

  test "POST /users returns validation errors when invalid" do
    json_post "/api/v1/users", user: { email: "", password: "short" }
    assert_response :unprocessable_entity
    assert_schema_conform(422)
    body = JSON.parse(response.body)
    assert body["errors"].any? { |e| e["source"]["pointer"] == "/data/attributes/email" }
  end

  test "POST /users rejects missing user param" do
    json_post "/api/v1/users", {}
    assert_response :bad_request
    body = JSON.parse(response.body)
    assert_equal "Missing Parameter", body.dig("errors", 0, "title")
  end

  test "login mints a JWT on valid credentials" do
    json_post "/api/v1/sessions", user: { email: "user@example.com", password: "password123" }
    assert_response :ok
    assert_schema_conform(200)
    assert response.headers["Authorization"].to_s.start_with?("Bearer ")
  end

  test "login returns 401 on invalid credentials" do
    json_post "/api/v1/sessions", user: { email: "user@example.com", password: "wrong" }
    assert_response :unauthorized
    assert_schema_conform(401)
    body = JSON.parse(response.body)
    assert_equal "Invalid credentials", body.dig("errors", 0, "title")
  end

  test "login returns 401 when user does not exist" do
    json_post "/api/v1/sessions", user: { email: "nobody@example.com", password: "password123" }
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
    json_post "/api/v1/sessions", user: { email: user.email, password: "password123" }
    response.headers["Authorization"]
  end
end
