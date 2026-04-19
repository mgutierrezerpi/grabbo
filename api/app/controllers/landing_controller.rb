class LandingController < ActionController::Base
  layout "landing"

  def index
    @categories = [
      { name: "Bebidas", icon: :coffee },
      { name: "Comidas", icon: :utensils },
      { name: "Postres", icon: :cookie }
    ]

    @news = [
      { kind: :a, meta: "12 ABR · 4 MIN",
        title: "Grabbo llega a 200 tiendas más del barrio" },
      { kind: :b, meta: "07 ABR · 3 MIN",
        title: "¿Te vas de vacaciones? Así funciona el modo pausa" },
      { kind: :c, meta: "28 MAR · 6 MIN",
        title: "Anual o mensual: ¿cuál ahorra más?" }
    ]
  end
end
