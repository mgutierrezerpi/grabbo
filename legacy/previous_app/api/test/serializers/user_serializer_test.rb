require "test_helper"

class UserSerializerTest < ActiveSupport::TestCase
  test "serializes a user as JSON:API" do
    payload = UserSerializer.new(users(:user)).serializable_hash
    data = payload[:data]
    assert_equal :user, data[:type]
    assert_equal "user@example.com", data[:attributes][:email]
    assert_equal "Test User", data[:attributes][:name]
  end
end
