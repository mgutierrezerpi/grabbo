require "test_helper"

class HomeControllerTest < ActionDispatch::IntegrationTest
  test "renders the agentic ecommerce landing page" do
    get root_path

    assert_response :success
    assert_select "h1", text: /A new way to shop with agents/
    assert_select "textarea#storefront_prompt"
    assert_select "article", minimum: 3
    assert_includes response.body, "Enabled categories"
    assert_includes response.body, "Agentic Ecommerce"
  end
end
