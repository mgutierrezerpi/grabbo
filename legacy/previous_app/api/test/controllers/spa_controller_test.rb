require "test_helper"

class SpaControllerTest < ActionDispatch::IntegrationTest
  setup do
    path = Rails.public_path.join("app/index.html")
    FileUtils.mkdir_p(path.dirname)
    File.write(path, "<!doctype html><html><body>spa</body></html>") unless File.exist?(path)
  end

  test "/app renders the SPA index" do
    get "/app"
    assert_response :success
    assert_match(/<html/, response.body)
  end

  test "nested /app paths render the SPA index" do
    get "/app/some/deep/client/route"
    assert_response :success
    assert_match(/<html/, response.body)
  end

  test "top-level unknown paths do not fall through to SPA" do
    get "/definitely-not-an-app-path-xyz"
    assert_response :not_found
  end

  test "API paths do not fall through to SPA" do
    get "/api/v1/me"
    assert_response :unauthorized
  end
end
