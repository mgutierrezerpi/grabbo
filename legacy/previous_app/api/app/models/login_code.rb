class LoginCode < ApplicationRecord
  TTL = 15.minutes
  CODE_LENGTH = 6

  belongs_to :user

  validates :code, presence: true, length: { is: CODE_LENGTH }
  validates :expires_at, presence: true

  scope :active, -> { where(consumed_at: nil).where("expires_at > ?", Time.current) }

  def self.issue!(user:)
    create!(
      user: user,
      code: SecureRandom.random_number(10**CODE_LENGTH).to_s.rjust(CODE_LENGTH, "0"),
      expires_at: TTL.from_now
    )
  end

  def consume!
    update!(consumed_at: Time.current)
  end

  def expired?
    expires_at <= Time.current
  end

  def consumed?
    consumed_at.present?
  end
end
