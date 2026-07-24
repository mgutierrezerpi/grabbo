class BlogPostsController < ActionController::Base
  layout "landing"

  def index
    @posts = Directus::BlogPost.published.recent
  end

  def show
    @post = Directus::BlogPost.find_by!(slug: params[:slug])
  end
end
