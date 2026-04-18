require "test_helper"

class AdminUserTest < ActiveSupport::TestCase
  test "fixture is valid" do
    assert admin_users(:admin).valid?
  end

  test "email is required" do
    au = AdminUser.new(password: "password123")
    assert_not au.valid?
    assert_includes au.errors[:email], "can't be blank"
  end

  test "password is required on create" do
    au = AdminUser.new(email: "new-admin@example.com")
    assert_not au.valid?
    assert_includes au.errors[:password], "can't be blank"
  end
end
