require "test_helper"

class ErrorSerializerTest < ActiveSupport::TestCase
  test "from_record maps attribute errors to JSON:API pointers" do
    record_error = Struct.new(:attribute, :message).new(:email, "is invalid")
    record = Struct.new(:errors).new([ record_error ])

    payload = ErrorSerializer.from_record(record).serializable_hash

    assert_equal 1, payload[:errors].size
    assert_equal "/data/attributes/email", payload[:errors].first[:source][:pointer]
    assert_equal "Invalid Attribute", payload[:errors].first[:title]
    assert_equal "is invalid", payload[:errors].first[:detail]
  end

  test "from_message wraps a single top-level error" do
    payload = ErrorSerializer.from_message(title: "Bad", detail: "nope").serializable_hash
    assert_equal [ { title: "Bad", detail: "nope" } ], payload[:errors]
  end
end
