#include "GameActors.h"
#include "PlayerShip.h"
#include "Missile.h"
#include "engine/InputManager.h"
#include "engine/Level.h"
#include "engine/PhysicsWorld.h"
#include <algorithm>
#include <cmath>
#include <memory>

namespace { constexpr int W=640, H=480; constexpr float pi=3.14159265358979323846F;
Vec2 aim(Vec2 from, Vec2 to, float speed) { const float dx=to.x-from.x, dy=to.y-from.y, d=std::max(1.0F,std::hypot(dx,dy)); return {dx*speed/d,dy*speed/d}; }
}
Enemy::Enemy(Vec2 p,int fw,int fh,int cols,int rows,int count,float ft):position_{p},fw_{fw},fh_{fh},columns_{cols},rows_{rows}
{ std::vector<int> frames; for(int i=0;i<count;++i)frames.push_back(i); animator_.add_clip("loop",AnimationClip{std::move(frames),ft,true}); animator_.play("loop"); }
void Enemy::on_added(PhysicsWorld& w){w.create_box(*this,position_,{static_cast<float>(fw_),static_cast<float>(fh_)},CollisionCategory::Enemy,CollisionCategory::Player|CollisionCategory::PlayerMissile,false);}
void Enemy::update(float dt,InputManager&,Level&){static_cast<void>(animator_.update(dt));}
void Enemy::after_physics(const PhysicsWorld& w){if(w.has_body(*this))position_=w.position(*this);}
void Enemy::on_collision(Actor&,Level&){}
void Enemy::render(Renderer& r)const{r.draw_sprite(texture(),animator_.frame(),fw_,fh_,columns_,rows_,position_,0,{1,1});}
Loner::Loner(Vec2 p):Enemy{p,64,64,4,4,16,0.09F}{}
void Loner::update(float dt,InputManager& in,Level& l){Enemy::update(dt,in,l); const float margin=32.0F; if(position_.x<margin)direction_=1; if(position_.x>W-margin)direction_=-1; l.physics_world().set_velocity(*this,{direction_*70.0F,0}); fire_timer_+=dt; if(fire_timer_>=2.0F){fire_timer_-=2.0F; if(auto* ship=l.find_actor<PlayerShip>())l.spawn(std::make_unique<EnemyProjectile>(position_,aim(position_,ship->position(),155.0F)));}}
Rusher::Rusher(Vec2 p):Enemy{p,64,32,4,6,24,0.08F}{}
void Rusher::update(float dt,InputManager& in,Level& l){Enemy::update(dt,in,l);l.physics_world().set_velocity(*this,{0,105});if(position_.y>H+32)l.destroy(*this);}
EnemyProjectile::EnemyProjectile(Vec2 p,Vec2 v):position_{p},velocity_{v},angle_{std::atan2(v.y,v.x)}{}
void EnemyProjectile::on_added(PhysicsWorld&w){w.create_box(*this,position_,{16,16},CollisionCategory::EnemyProjectile,static_cast<CollisionMask>(CollisionCategory::Player),true,true);w.set_velocity(*this,velocity_);}
void EnemyProjectile::update(float dt,InputManager&,Level&l){angle_+=dt*5.0F;if(position_.x<-24||position_.x>W+24||position_.y<-24||position_.y>H+24)l.destroy(*this);}
void EnemyProjectile::after_physics(const PhysicsWorld&w){position_=w.position(*this);}
void EnemyProjectile::on_collision(Actor& other,Level&l){if(!hit_&&dynamic_cast<PlayerShip*>(&other)){hit_=true;l.destroy(*this);}}
void EnemyProjectile::render(Renderer&r)const{r.draw_sprite("assets/EnWeap6.bmp",0,16,16,8,1,position_,angle_,{1,1});}
Explosion::Explosion(Vec2 p):position_{p}{animator_.add_clip("once",AnimationClip{{0,1,2,3,4,5,6,7,8,9},0.08F,false});animator_.play("once");}
void Explosion::update(float dt,InputManager&,Level&l){if(animator_.update(dt))l.destroy(*this);}
void Explosion::render(Renderer&r)const{r.draw_sprite("assets/explode64.bmp",animator_.frame(),64,64,5,2,position_,0,{1,1});}
RespawnTimer::RespawnTimer(int w,int h):width_{w},height_{h}{}
void RespawnTimer::update(float dt,InputManager&,Level&l){elapsed_+=dt;if(elapsed_>=2){l.spawn(std::make_unique<PlayerShip>(width_,height_,1.25F));l.destroy(*this);}}
void RespawnTimer::render(Renderer&)const{}
ShooterSpawner::ShooterSpawner(int w):width_{w}{}
void ShooterSpawner::update(float dt,InputManager&,Level&l){elapsed_+=dt;std::uniform_real_distribution<float>x(40.0F,static_cast<float>(width_)-40.0F);if(elapsed_>=3){elapsed_-=3;l.spawn(std::make_unique<Rusher>(Vec2{x(random_),-16}));}loner_elapsed_+=dt;if(loner_elapsed_>=5){loner_elapsed_-=5;l.spawn(std::make_unique<Loner>(Vec2{x(random_),64}));}}
