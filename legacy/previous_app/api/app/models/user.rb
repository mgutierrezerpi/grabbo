class User < ApplicationRecord
  include Devise::JWT::RevocationStrategies::JTIMatcher

  devise :registerable, :rememberable,
         :jwt_authenticatable, jwt_revocation_strategy: self

  validates :email, presence: true, uniqueness: { case_sensitive: false },
                    format: { with: URI::MailTo::EMAIL_REGEXP }

  has_many :login_codes, dependent: :destroy

  before_validation :downcase_email

  def self.ransackable_attributes(_auth_object = nil)
    %w[id email name created_at updated_at]
  end

  private

  def downcase_email
    self.email = email.to_s.downcase.strip
  end
end
