if Rails.env.development?
  AdminUser.find_or_create_by!(email: "admin@example.com") do |u|
    u.password = "password123"
  end

  User.find_or_create_by!(email: "user@example.com") do |u|
    u.password = "password123"
    u.name = "Test User"
  end

  User.find_or_create_by!(email: "client@example.com") do |u|
    u.password = "password123"
    u.name = "Client"
  end
end
