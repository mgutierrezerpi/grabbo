module Api
  module V1
    class SessionsController < ApiController
      # POST /api/v1/sessions — devise-jwt dispatches a token via Authorization
      # response header when the credentials validate.
      def create
        user = User.find_by(email: login_params[:email].to_s.downcase)
        unless user&.valid_password?(login_params[:password])
          return render_error ErrorSerializer.from_message(
            title: "Invalid credentials",
            detail: "Email or password is invalid"
          ), status: :unauthorized
        end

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
        params.require(:user).permit(:email, :password)
      end
    end
  end
end
