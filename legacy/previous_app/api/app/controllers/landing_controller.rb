class LandingController < ActionController::Base
  layout "landing"

  def index
    @hero = Directus::LandingHero.current
    @categories = [
      { name: "Bebidas", icon: :coffee },
      { name: "Comidas", icon: :utensils },
      { name: "Postres", icon: :cookie }
    ]
    @posts = Directus::BlogPost.published.recent.first(3)
  end
end
