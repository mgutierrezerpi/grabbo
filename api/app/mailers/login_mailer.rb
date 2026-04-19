class LoginMailer < ApplicationMailer
  default from: ENV.fetch("DEVISE_MAILER_SENDER", "no-reply@grabbo.local")

  def code(login_code)
    @user = login_code.user
    @code = login_code.code
    @expires_in = ((login_code.expires_at - Time.current) / 60).round

    if ActiveModel::Type::Boolean.new.cast(ENV["LOG_AUTH_CODES"])
      Rails.logger.info("[LoginMailer] code for #{@user.email}: #{@code}")
    end

    mail(to: @user.email, subject: "Tu código para entrar a Grabbo")
  end
end
