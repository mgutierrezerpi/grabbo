class UserSerializer < ApplicationSerializer
  set_type :user
  attributes :email, :name, :created_at
end
