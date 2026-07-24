class DropCmsTables < ActiveRecord::Migration[8.1]
  def up
    drop_table :landing_heroes, if_exists: true
    drop_table :blog_posts, if_exists: true
    drop_table :media_assets, if_exists: true
  end

  def down
    raise ActiveRecord::IrreversibleMigration
  end
end
