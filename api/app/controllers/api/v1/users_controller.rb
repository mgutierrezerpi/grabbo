module Api
  module V1
    class UsersController < ApiController
      include Authenticatable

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

      def user_params
        params.require(:user).permit(:name)
      end
    end
  end
end
