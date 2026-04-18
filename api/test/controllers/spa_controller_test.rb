require "test_helper"

class SpaControllerTest < ActionDispatch::IntegrationTest
  setup do
    path = Rails.public_path.join("index.html")
    FileUtils.mkdir_p(path.dirname)
    File.write(path, "<!doctype html><html><body>spa</body></html>") unless File.exist?(path)
  end

  test "root renders the SPA index" do
    get "/"
    assert_response :success
    assert_match(/<html/, response.body)
  end

  test "unknown top-level paths fall through to SPA" do
    get "/dashboard"
    assert_response :success
    assert_match(/<html/, response.body)
  end

  test "nested unknown paths fall through to SPA" do
    get "/some/deep/client/route"
    assert_response :success
  end

  test "API paths do not fall through to SPA" do
    get "/api/v1/me"
    assert_response :unauthorized
  end
end
