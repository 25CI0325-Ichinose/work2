//-------------------------------------------------------------------
//NPC
//-------------------------------------------------------------------
#include  "MyPG.h"
#include  "NPC.h"
#include  "player.h"
#include  "eventEngine.h"

namespace  npc
{
	Resource::WP  Resource::instance;
	//-------------------------------------------------------------------
	//リソースの初期化
	bool  Resource::Initialize()
	{
		this->NPC = DG::Image::Create("./data/NPC/Pray.png");
		this->S = DG::Font::Create("x12y16pxLineLinker", 24, 36, 100);
		return true;
	}
	//-------------------------------------------------------------------
	//リソースの解放
	bool  Resource::Finalize()
	{
		this->NPC.reset();
		this->S.reset();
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

		//★データ初期化

		this->render2D_Priority[1] = 0.5f;
		this->hitbase = ML::Box2D(-8, -16, 16, 32);
		this->pos.x = 700;
		this->pos.y = 750;
		this->hitflag = false;
		this->msg = false;
		//★タスクの生成

		return  true;
	}
	//-------------------------------------------------------------------
	//「終了」タスク消滅時に１回だけ行う処理
	bool  Object::Finalize()
	{
		//★データ＆タスク解放


		if (!ge->QuitFlag() && this->nextTaskCreate) {
			//★引き継ぎタスクの生成
		}

		return  true;
	}
	//-------------------------------------------------------------------
	//「更新」１フレーム毎に行う処理
	void  Object::UpDate()
	{
		auto inp = ge->in1->GetState();
		this->cnt++;
		if (this->cnt >= 10) {
			this->cnt = 0;
			this->anim++;
			if (this->anim >= 2) {
				this->anim = 0;
			}
		}
		auto ev = ge->GetTask<eventEngine::Object>("イベント", "実行エンジン");
		auto player = ge->GetTask<BChara>("プレイヤー", "Shadow");
		if (player) {

			// プレイヤー当たり判定
			ML::Box2D pHit =
				player->hitbase.OffsetCopy(player->pos);

			// NPC当たり判定
			ML::Box2D nHit =
				this->hitbase.OffsetCopy(this->pos);

			// 接触判定
			if (pHit.Hit(nHit)) {
				this->hitflag = true;
				if (inp.SE.down) {
					this->msg = true;
					if (auto ev = eventEngine::Object::Create_Mutex()) {
						ev->Set("./data/event/event0000.txt");
					}
				}
			}
			else {
				this->hitflag = false;
			}
			if (!ev) {
				this->msg = false;
			}	
		}
	}
	//-------------------------------------------------------------------
	//「２Ｄ描画」１フレーム毎に行う処理
	void  Object::Render2D_AF()
	{

		{
			ML::Box2D draw(-256, -128, 512, 256);
			draw.Offset(this->pos);
			draw.Offset(-ge->camera2D.x, -ge->camera2D.y);
			ML::Box2D src(128 * (anim % 4), ((anim / 3) + 1) * 128, 128, 64);
			this->res->NPC->Draw(draw, src);
		}
		{
			if (this->hitflag && !msg) {
				{
					string A;
					A = "Press A";
					ML::Box2D draw(600, 700, 300, 300);
					draw.Offset(-ge->camera2D.x, -ge->camera2D.y);
					this->res->S->DrawF(
						draw,
						A,
						DG::Font::x2,
						ML::Color(1, 1, 1, 1),
						ML::Color(1, 1, 1, 1));
				}
			}
		}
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
	Object::Object() {}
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