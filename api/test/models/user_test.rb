require "test_helper"

class UserTest < ActiveSupport::TestCase
  test "fixture is valid" do
    assert users(:user).valid?
  end

  test "email is required" do
    user = User.new(password: "password123")
    assert_not user.valid?
    assert_includes user.errors[:email], "can't be blank"
  end

  test "password is required on create" do
    user = User.new(email: "new@example.com")
    assert_not user.valid?
    assert_includes user.errors[:password], "can't be blank"
  end

  test "JTIMatcher seeds jti on create" do
    user = User.create!(email: "fresh@example.com", password: "password123")
    assert_not_nil user.jti
  end
end
