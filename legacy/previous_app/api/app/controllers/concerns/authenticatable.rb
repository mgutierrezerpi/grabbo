module Authenticatable
  extend ActiveSupport::Concern

  included do
    before_action :authenticate_api_user!
  end

  private

  # current_user triggers the :jwt warden strategy (from devise-jwt) but — unlike
  # Devise's authenticate_user! — does not throw :warden, so we control the 401
  # response shape directly instead of hitting ActiveAdmin's failure_app.
  def authenticate_api_user!
    return if current_user

    render json: ErrorSerializer.from_message(
      title: "Unauthorized",
      detail: "Missing or invalid token"
    ).serializable_hash, status: :unauthorized
  end
end
