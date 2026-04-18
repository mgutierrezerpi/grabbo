class ErrorSerializer
  def initialize(errors:)
    @body = { errors: errors }
  end

  def serializable_hash
    @body
  end

  def self.from_record(record)
    errors = record.errors.map do |error|
      {
        source: { pointer: "/data/attributes/#{error.attribute}" },
        title: "Invalid Attribute",
        detail: error.message
      }
    end
    new(errors: errors)
  end

  def self.from_message(title:, detail:)
    new(errors: [ { title: title, detail: detail } ])
  end
end
