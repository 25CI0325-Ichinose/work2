//-------------------------------------------------------------------
//ゲーム本編
//-------------------------------------------------------------------
#include  "MyPG.h"
#include  "Game.h"
#include  "map.h"
#include  "GRmap.h"
#include  "wall.h"
#include  "house.h"
#include  "tree.h"
#include  "salt.h"
#include  "brush.h"
#include  "player.h"
#include  "NPC.h"
#include  "Enemy.h"
#include  "Item.h"
#include  "eventEngine.h"
#include  "sound.h"

namespace  Game
{
	Resource::WP  Resource::instance;
	//-------------------------------------------------------------------
	//リソースの初期化
	bool  Resource::Initialize()
	{
		return true;
	}
	//-------------------------------------------------------------------
	//リソースの解放
	bool  Resource::Finalize()
	{
		return true;
	}
	//-------------------------------------------------------------------
	//「初期化」タスク生成時に１回だけ行う処理
	bool  Object::Initialize()
	{
		//スーパークラス初期化
		__super::Initialize(defGroupName, defName, true);
		//リソースクラス生成orリソース共有
		this->res = Resource::Create();

		bgm::Init();
		bgm::LoadFile("BGM", "./data/sound/orehamou.mp3");
		bgm::SetStartPos("BGM");
		//★データ初期化
		ge->camera2D = ML::Box2D(0, 0, 1920, 1080);	//取りあえず初期値設定
		ge->evflags.clear();						//本来はnewゲーム＆loadゲームでクリアする
		//map<string, string> m;
		//★タスクの生成
		bgm::Play("BGM");
		//イベントエンジン起動
		/*if (auto ev = eventEngine::Object::Create_Mutex()) {
			ev->Set("./data/event/event0000.txt");
		}*/
		auto  BG = Map::Object::Create(true);
		auto  WL = wall::Object::Create(true);
		auto  HS = house::Object::Create(true);
		auto  TR = tree::Object::Create(true);
		auto  SL = salt::Object::Create(true);
		auto  BR = brush::Object::Create(true);
		auto  GR = GR::Object::Create(true);
		auto  NPC = npc::Object::Create(true);
		for (int e = 0; e <= 3; e++) {
			auto EM = enemy::Object::Create(true);
			EM->pos.x = 1500.0f + e * 1000;
			EM->pos.y = 800;
		}
		for (int i = 0; i < 15; i++) {
			auto TM = item::Object::Create(true);
			TM->pos.x = 300.0f + i * 400;
			TM->pos.y = 800;
		}
		BG->Load("./data/mapdata/map2D_背景.txt");
		GR->Load("./data/mapdata/map2D_地面.txt");
		WL->Load("./data/mapdata/map2D_壁.txt");
		HS->Load("./data/mapdata/map2D_屋敷.txt");
		TR->Load("./data/mapdata/map2D_木枝.txt");
		SL->Load("./data/mapdata/map2D_神像.txt");
		BR->Load("./data/mapdata/map2D_雑草.txt");
		auto  PL = player::Object::Create(true);
		PL->pos.x = 30 ;
		PL->pos.y = 680;
		return  true;
	}
	//-------------------------------------------------------------------
	//「終了」タスク消滅時に１回だけ行う処理
	bool  Object::Finalize()
	{
		//★データ＆タスク解放
		ge->KillAll_G("本編");
		ge->KillAll_G("マップ");
		ge->KillAll_G("プレイヤー");
		ge->KillAll_G("NPC");

		if (!ge->QuitFlag() && this->nextTaskCreate) {
			//★引き継ぎタスクの生成
		}

		return  true;
	}
	//-------------------------------------------------------------------
	//「更新」１フレーム毎に行う処理
	void  Object::UpDate()
	{
		auto PL = ge->GetTask<player::Object>("本編", "Shawdow");
		auto inp = ge->in1->GetState();
	}
	//-------------------------------------------------------------------
	//「２Ｄ描画」１フレーム毎に行う処理
	void  Object::Render2D_AF()
	{
	}

	//★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★
	//以下は基本的に変更不要なメソッド
	//★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★
	//-------------------------------------------------------------------
	//タスク生成窓口
	Object::SP  Object::Create(bool  flagGameEnginePushBack_)
	{
		Object::SP  ob = Object::SP(new  Object());
		if (ob) {
			ob->me = ob;
			if (flagGameEnginePushBack_) {
				ge->PushBack(ob);//ゲームエンジンに登録
				
			}
			if (!ob->B_Initialize()) {
				ob->Kill();//イニシャライズに失敗したらKill
			}
			return  ob;
		}
		return nullptr;
	}
	//-------------------------------------------------------------------
	bool  Object::B_Initialize()
	{
		return  this->Initialize();
	}
	//-------------------------------------------------------------------
	Object::~Object() { this->B_Finalize(); }
	bool  Object::B_Finalize()
	{
		auto  rtv = this->Finalize();
		return  rtv;
	}
	//-------------------------------------------------------------------
	Object::Object() {	}
	//-------------------------------------------------------------------
	//リソースクラスの生成
	Resource::SP  Resource::Create()
	{
		if (auto sp = instance.lock()) {
			return sp;
		}
		else {
			sp = Resource::SP(new  Resource());
			if (sp) {
				sp->Initialize();
				instance = sp;
			}
			return sp;
		}
	}
	//-------------------------------------------------------------------
	Resource::Resource() {}
	//-------------------------------------------------------------------
	Resource::~Resource() { this->Finalize(); }
}