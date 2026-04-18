module Api
  module V1
    class UsersController < ApiController
      include Authenticatable
      skip_before_action :authenticate_api_user!, only: :create

      def create
        user = User.new(signup_params)
        if user.save
          sign_in(user, store: false)
          render_resource UserSerializer.new(user), status: :created
        else
          render_error ErrorSerializer.from_record(user)
        end
      end

      def show
        render_resource UserSerializer.new(current_user)
      end

      def update
        if current_user.update(user_params)
          render_resource UserSerializer.new(current_user)
        else
          render_error ErrorSerializer.from_record(current_user)
        end
      end

      private

      def signup_params
        params.require(:user).permit(:email, :password, :name)
      end

      def user_params
        params.require(:user).permit(:name)
      end
    end
  end
end
