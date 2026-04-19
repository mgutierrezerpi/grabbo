require "test_helper"

class UserTest < ActiveSupport::TestCase
  test "fixture is valid" do
    assert users(:user).valid?
  end

  test "email is required" do
    user = User.new
    assert_not user.valid?
    assert_includes user.errors[:email], "can't be blank"
  end

  test "email format is validated" do
    user = User.new(email: "not-an-email")
    assert_not user.valid?
    assert_includes user.errors[:email], "is invalid"
  end

  test "email is normalized to lowercase on save" do
    user = User.create!(email: "Mixed@Example.COM")
    assert_equal "mixed@example.com", user.email
  end

  test "JTIMatcher seeds jti on create" do
    user = User.create!(email: "fresh@example.com")
    assert_not_nil user.jti
  end
end
