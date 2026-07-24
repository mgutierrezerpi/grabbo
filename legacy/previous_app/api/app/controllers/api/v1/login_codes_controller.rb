module Api
  module V1
    class LoginCodesController < ApiController
      # POST /api/v1/login_codes — issues a single-use login code for the email.
      # If no user exists yet for the email, creates one (passwordless signup).
      # Always responds 202 to avoid leaking which emails have accounts.
      def create
        email = code_params[:email].to_s.downcase.strip
        name  = code_params[:name].to_s.strip.presence

        if email.blank? || !email.match?(URI::MailTo::EMAIL_REGEXP)
          return render_error ErrorSerializer.from_message(
            title: "Invalid email",
            detail: "Email is invalid"
          ), status: :unprocessable_entity
        end

        user = User.find_or_initialize_by(email: email)
        user.name = name if name && user.name.blank?
        user.save!

        login_code = LoginCode.issue!(user: user)
        LoginMailer.code(login_code).deliver_later

        head :accepted
      end

      private

      def code_params
        params.require(:user).permit(:email, :name)
      end
    end
  end
end
