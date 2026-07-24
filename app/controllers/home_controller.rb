class HomeController < ApplicationController
  def index
    @categories = [
      "Streetwear",
      "Home Goods",
      "Coffee",
      "Skincare",
      "Outdoor",
      "Gadgets"
    ]

    @products = [
      {
        name: "Canvas Weekender",
        category: "Streetwear",
        price: "$84",
        visual: "bag",
        description: "Structured carryall with a product story tuned for fast checkout."
      },
      {
        name: "Ceramic Pour Set",
        category: "Coffee",
        price: "$48",
        visual: "bottle",
        description: "Bundled hero product with accessory recommendations and gift copy."
      },
      {
        name: "Desk Ritual Lamp",
        category: "Home Goods",
        price: "$126",
        visual: "lamp",
        description: "Warm editorial placement for shoppers browsing focused workspaces."
      }
    ]
  end
end
