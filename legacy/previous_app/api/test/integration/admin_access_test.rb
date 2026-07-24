require "test_helper"

class AdminAccessTest < ActionDispatch::IntegrationTest
  include Devise::Test::IntegrationHelpers

  test "unauthenticated visitor is redirected to sign in" do
    get "/admin"
    assert_redirected_to new_admin_user_session_path
  end

  test "admin user reaches dashboard" do
    sign_in admin_users(:admin)
    get "/admin"
    assert_response :success
  end

  test "admin can list users in the admin panel" do
    sign_in admin_users(:admin)
    get "/admin/users"
    assert_response :success
  end

  test "admin can list admin users in the admin panel" do
    sign_in admin_users(:admin)
    get "/admin/admin_users"
    assert_response :success
  end
end
