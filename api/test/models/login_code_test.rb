require "test_helper"

class LoginCodeTest < ActiveSupport::TestCase
  test "active scope excludes expired codes" do
    assert_not_includes LoginCode.active, login_codes(:expired)
  end

  test "active scope excludes consumed codes" do
    assert_not_includes LoginCode.active, login_codes(:consumed)
  end

  test "active scope includes current codes" do
    assert_includes LoginCode.active, login_codes(:active)
  end

  test "issue! generates a 6-digit code with TTL" do
    code = LoginCode.issue!(user: users(:user))
    assert_equal LoginCode::CODE_LENGTH, code.code.length
    assert_match(/\A\d{6}\z/, code.code)
    assert_in_delta LoginCode::TTL.from_now.to_f, code.expires_at.to_f, 1.0
  end

  test "consume! marks the code as used" do
    code = login_codes(:active)
    code.consume!
    assert code.consumed?
    assert_not LoginCode.active.exists?(code.id)
  end

  test "expired? reflects expiration" do
    assert login_codes(:expired).expired?
    assert_not login_codes(:active).expired?
  end
end
