class AddPasswordlessAuth < ActiveRecord::Migration[8.1]
  def change
    create_table :login_codes do |t|
      t.references :user, null: false, foreign_key: true
      t.string :code, null: false
      t.datetime :expires_at, null: false
      t.datetime :consumed_at
      t.timestamps
    end

    add_index :login_codes, [:user_id, :code], unique: true

    change_column_null :users, :encrypted_password, true
    change_column_default :users, :encrypted_password, nil
  end
end
