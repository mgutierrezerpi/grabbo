require "test_helper"

class Api::DocsControllerTest < ActionDispatch::IntegrationTest
  setup do
    path = Rails.root.join("docs", "openapi.yaml")
    FileUtils.mkdir_p(path.dirname)
    File.write(path, "openapi: 3.0.3\n") unless File.exist?(path)
  end

  test "serves the generated openapi document" do
    get "/api/docs/openapi.yaml"
    assert_response :success
    assert_equal "text/yaml", response.media_type
  end

  test "swagger ui engine is mounted" do
    get "/api/v1/docs"
    assert_includes [ 200, 301, 302 ], response.status
  end
end
