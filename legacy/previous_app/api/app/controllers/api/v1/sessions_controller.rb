module Api
  module V1
    class SessionsController < ApiController
      # POST /api/v1/sessions — verify a one-time login code for the email.
      # devise-jwt dispatches a token via Authorization response header on success.
      def create
        email = login_params[:email].to_s.downcase.strip
        code  = login_params[:code].to_s.strip
        user  = User.find_by(email: email)

        login_code = user&.login_codes&.active&.find_by(code: code)

        unless login_code
          return render_error ErrorSerializer.from_message(
            title: "Invalid code",
            detail: "Code is invalid or expired"
          ), status: :unauthorized
        end

        login_code.consume!
        sign_in(user, store: false)
        render_resource UserSerializer.new(user)
      end

      # DELETE /api/v1/sessions — devise-jwt revocation middleware matches the
      # request and rotates the user's jti before we get here.
      def destroy
        head :no_content
      end

      private

      def login_params
        params.require(:user).permit(:email, :code)
      end
    end
  end
end
