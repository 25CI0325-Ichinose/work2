//-------------------------------------------------------------------
//タイトル
//-------------------------------------------------------------------
#include  "MyPG.h"
#include  "Title.h"
#include  "Game.h"

namespace  Title
{
	Resource::WP  Resource::instance;
	//-------------------------------------------------------------------
	//リソースの初期化
	bool  Resource::Initialize()
	{
		this->BG = DG::Image::Create("./data/image/BG.png");
		this->Title = DG::Image::Create("./data/image/Title.png");
		this->Start = DG::Image::Create("./data/image/Start.png");
		return true;
	}
	//-------------------------------------------------------------------
	//リソースの解放
	bool  Resource::Finalize()
	{
		this->BG.reset();
		this->Title.reset();
		this->Start.reset();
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
		this->x = -1920.0f;
		this->y = -1500.0f;
		this->vx = 0.0f;
		this->vy = 0.0f;
		this->Blink = 0;
		this->flash = true;
		this->dplay = false;
		this->sence = false;
		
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
			auto GM = Game::Object::Create(true);
		}

		return  true;
	}
	//-------------------------------------------------------------------
	//「更新」１フレーム毎に行う処理
	void  Object::UpDate()
	{
		this->Blink++;
		this->vx += 3.8f;
		this->vy += 0.8f;
		this->x += this->vx;
		this->y += this->vy;
		float wall = 0.0f;
		float ground = 50.0f;
		if (Blink % 20 == 0) {
			this->flash = !this->flash;
		}
		if (this->x >= wall) {
			this->x = wall;
			vx *= -0.3f;
		}
		if (this->y >= ground) {
			this->y = ground;
			vy *= -0.3f;
		}
		if (this->vy <=0.0f) {
			this->dplay = true;
		}
		auto inp = ge->in1->GetState();
		if (inp.ST.down && this->dplay) {
				this->Kill();
		}
	}
	//-------------------------------------------------------------------
	//「２Ｄ描画」１フレーム毎に行う処理
	void  Object::Render2D_AF()
	{
		{
			ML::Box2D draw(this->x, 0, 1920, 1200);
			ML::Box2D src(0, 0, 1920, 1080);
			draw.Offset(this->pos);
			this->res->BG->Draw(draw, src);
		}
		{
			ML::Box2D draw(450, this->y, 1000, 744);
			ML::Box2D src(0, 0, 1536, 1024);
			draw.Offset(this->pos);
			this->res->Title->Draw(draw, src);
		}
		{
			if (this->dplay == true) {
				if (flash) {
					ML::Box2D draw(550, 600, 800, 544);
					ML::Box2D src(0, 0, 1536, 1024);
					draw.Offset(this->pos);
					this->res->Start->Draw(draw, src);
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