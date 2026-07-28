//-------------------------------------------------------------------
//アイテム
//-------------------------------------------------------------------
#include  "MyPG.h"
#include  "Item.h"
#include  "player.h"

namespace  item
{
	Resource::WP  Resource::instance;
	//-------------------------------------------------------------------
	//リソースの初期化
	bool  Resource::Initialize()
	{
		this->item = DG::Image::Create("./data/image/STAR.png");
		return true;
	}
	//-------------------------------------------------------------------
	//リソースの解放
	bool  Resource::Finalize()
	{
		this->item.reset();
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
		this->render2D_Priority[1] = 0.4f;
		this->hitbase = ML::Box2D(-32, -32, 64, 64);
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
		this->cnt++;
		this->animcnt++;
		if (this->unhit > 0) { this->unhit--; }
		Motion nm = this->motion;
		switch (this->motion) {
		case Motion::Stand:
			break;
		case Motion::Lose:
			this->pos.y -= 3;
			if (this->cnt > 20) {
				this->Kill();
			}
			break;
		}
	}
	//-------------------------------------------------------------------
	//「２Ｄ描画」１フレーム毎に行う処理
	void  Object::Render2D_AF()
	{
		BChara::DrawInfo di = this->Anim();
		di.draw.Offset(this->pos);
		//スクロール対応
		di.draw.Offset(-ge->camera2D.x, -ge->camera2D.y);
		this->res->item->Draw(di.draw, di.src);
	}
	BChara::DrawInfo	Object::Anim()
	{
		BChara::DrawInfo imageTable[] = {
			{ ML::Box2D(-32,-32,64,64), ML::Box2D(0,0,32,32),ML::Color(1,1,1,1)  },
			{ ML::Box2D(-32,-32,64,64), ML::Box2D(32,0,32,32),ML::Color(1,1,1,1) },
			{ ML::Box2D(-32,-32,64,64), ML::Box2D(64,0,32,32),ML::Color(1,1,1,1) },
			{ ML::Box2D(-32,-32,64,64), ML::Box2D(96,0,32,32),ML::Color(1,1,1,1) },
		};
		BChara::DrawInfo  rtv;
		int  work;
		work = this->animcnt / 8;
		work %= 4;
		rtv = imageTable[work];
		return rtv;
	}
	void Object::Received(BChara* from_, AtkInfo at_)
	{
		auto PL = dynamic_cast<player::Object*>(from_);
		if (this->motion != Motion::Stand) {
			return;
		}
		this->UpdateMotion(Motion::Lose);
		PL->AddItem(ItemID::star);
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