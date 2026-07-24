require "test_helper"

class BlogTest < ActionDispatch::IntegrationTest
  setup do
    # SpaControllerTest seeds public/index.html which shadows the root route via
    # the static-file server. Move it aside so GET / actually hits LandingController.
    @stashed_index = Rails.public_path.join("index.html")
    if File.exist?(@stashed_index)
      @stashed_contents = File.read(@stashed_index)
      File.delete(@stashed_index)
    end

    stub_directus_blog_posts
    stub_directus_landing_hero
  end

  teardown do
    File.write(@stashed_index, @stashed_contents) if @stashed_contents
  end

  test "GET /blog renders published posts and excludes drafts" do
    get "/blog"
    assert_response :success
    assert_select "h3.news-card__title", text: "Grabbo llega a 200 tiendas más"
    assert_select "h3.news-card__title", text: "Borrador interno", count: 0
  end

  test "GET /blog/:slug renders the post" do
    get blog_post_path("grabbo-llega-a-200-tiendas")
    assert_response :success
    assert_select "h1.blog-post__title", text: "Grabbo llega a 200 tiendas más"
  end

  test "GET /blog/:slug for a missing slug 404s" do
    stub_request(:get, %r{http://directus\.test/items/blog_posts.*})
      .to_return(status: 200, body: { data: [] }.to_json, headers: { "Content-Type" => "application/json" })

    get blog_post_path("no-existe")
    assert_response :not_found
  end

  test "landing index shows latest published posts in the news section" do
    get "/"
    assert_response :success
    assert_select "h3.news-card__title a", text: "Grabbo llega a 200 tiendas más"
  end

  test "landing nav links to /blog" do
    get "/"
    assert_response :success
    assert_select "a[href=?]", "/blog", text: /NOVEDADES/
  end

  private

  def stub_directus_blog_posts
    posts = [
      {
        "id" => 1,
        "status" => "published",
        "title" => "Grabbo llega a 200 tiendas más",
        "slug" => "grabbo-llega-a-200-tiendas",
        "excerpt" => "Nuestro plan de expansión sigue creciendo.",
        "body" => "## Más cerca\n\nHoy sumamos **200 tiendas nuevas**.",
        "kind" => "a",
        "meta_label" => "12 ABR · 4 MIN",
        "published_at" => 1.day.ago.iso8601,
        "hero_image" => nil
      },
      {
        "id" => 2,
        "status" => "draft",
        "title" => "Borrador interno",
        "slug" => "borrador-interno",
        "excerpt" => "No publicado.",
        "body" => "TODO.",
        "kind" => "b",
        "meta_label" => nil,
        "published_at" => nil,
        "hero_image" => nil
      }
    ]

    stub_request(:get, %r{http://directus\.test/items/blog_posts.*})
      .to_return(status: 200, body: { data: posts }.to_json, headers: { "Content-Type" => "application/json" })
  end

  def stub_directus_landing_hero
    stub_request(:get, "http://directus.test/items/landing_hero")
      .to_return(
        status: 200,
        body: {
          data: {
            "id" => 1,
            "heading" => "Ahorra cada día con Grabbo",
            "subheading" => "Suscríbete por $1 al mes.",
            "primary_cta_label" => "Empieza gratis",
            "primary_cta_url" => "/app/auth?signup=1",
            "secondary_cta_label" => "Cómo funciona",
            "secondary_cta_url" => "#como-usar",
            "image" => nil
          }
        }.to_json,
        headers: { "Content-Type" => "application/json" }
      )
  end
end
