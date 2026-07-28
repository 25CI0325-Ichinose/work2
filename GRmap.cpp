//-------------------------------------------------------------------
//地面マップ
//-------------------------------------------------------------------
#include  "MyPG.h"
#include  "GRmap.h"
#include  "player.h"
namespace  GR
{
	Resource::WP  Resource::instance;
	//-------------------------------------------------------------------
	//リソースの初期化
	bool  Resource::Initialize()
	{
		this->star = DG::Image::Create("./data/image/STAR.png");
		this->Idle = DG::Image::Create("./data/image/Idle.png");
		this->score = DG::Font::Create("x12y16pxLineLinker", 24, 36, 100);
		return true;
	}
	//-------------------------------------------------------------------
	//リソースの解放
	bool  Resource::Finalize()
	{
		this->star.reset();
		this->score.reset();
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
		this->pos.x = 50;
		this->pos.y = 50;
		this->cnt = 0;
		this->anim = 0;
		//
		for (int y = 0; y < 25; y++) {
			for (int x = 0; x < 150; x++) {
				this->arr[y][x] = 0;
			}
		}
		this->sizeX = 0;
		this->sizeY = 0;
		this->hitbase = ML::Box2D(0, 0, 0, 0);
		//
		for (int c = 0; c < (11 * 12); c++) {
			int x = (c % 11);
			int y = (c / 11);
			this->chip[c] = ML::Box2D(x * 32, y * 32, 32, 32);
		}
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
		cnt++;
		if (cnt >= 10) {
			cnt = 0;
			anim++;
			if (anim >= 8) {
				anim = 0;;
			}
		}

	}
	//-------------------------------------------------------------------
	//「２Ｄ描画」１フレーム毎に行う処理
	void  Object::Render2D_AF()
	{
		auto PL = ge->GetTask<player::Object>("プレイヤー", "Shadow");
		{
			ML::Box2D draw(-32, -32, 64, 64);
			draw.Offset(this->pos);
			ML::Box2D src(32 * (anim % 4), 0, 32, 32);
				this->res->star->Draw(draw, src);
		}
		{
			string SC;
			SC = " " + to_string(PL->inventory.size()) + "/" + to_string(PL->inventory.size());
			ML::Box2D draw(15, -15, 256, 256);
			draw.Offset(this->pos);
			this->res->score->DrawF(draw, SC, DG::Font::x4, ML::Color(1, 0, 0, 0), ML::Color(1, 1, 1, 1));
		}
		//カメラが完全にマップ外を指しているか調べる
		if (false == this->hitbase.Hit(ge->camera2D)) {
			return; //完全に外に出ていたらその時点で描画処理を取りやめる
		}

		//カメラとマップが重なっている範囲だけの矩形を作る
		ML::Rect  c = {
			ge->camera2D.x,
			ge->camera2D.y,
			ge->camera2D.x + ge->camera2D.w,
			ge->camera2D.y + ge->camera2D.h };
		ML::Rect  m = {
			this->hitbase.x,
			this->hitbase.y,
			this->hitbase.x + this->hitbase.w,
			this->hitbase.y + this->hitbase.h };
		//２つの矩形の重なっている範囲だけの矩形を求める
		ML::Rect  isr;
		isr.left = max(c.left, m.left);
		isr.top = max(c.top, m.top);
		isr.right = min(c.right, m.right);
		isr.bottom = min(c.bottom, m.bottom);


		//ループ範囲を決定
		int sx, sy, ex, ey;
		sx = isr.left / 40;
		sy = isr.top / 40;
		ex = (isr.right - 1) / 40;
		ey = (isr.bottom - 1) / 40;
		//画面内の範囲だけ描画
		for (int y = sy; y <= ey; y++) {
			for (int x = sx; x <= ex; x++) {
				ML::Box2D draw(0, 0, 40, 40);
				int chip = this->arr[y][x];
				draw.Offset(x * 40, y * 40);

				//スクロール対応
				draw.Offset(-ge->camera2D.x, -ge->camera2D.y);

				this->GR->Draw(draw, this->chip[chip]);
			}
		}
	}

	bool Object::Load(const string& fpath_)
	{
		//
		ifstream fin(fpath_);
		if (!fin) { return false; }

		string chipFileName, chipFilePath;
		fin >> chipFileName;
		chipFilePath = "./data/image/Final/" + chipFileName;
		this->GR = DG::Image::Create(chipFilePath);
		//
		fin >> this->sizeX >> this->sizeY;
		this->hitbase = ML::Box2D(0, 0, this->sizeX * 40, this->sizeY * 40);

		//
		for (int y = 0; y < this->sizeY; y++) {
			for (int x = 0; x < this->sizeX; x++) {
				fin >> this->arr[y][x];
			}
		}
		fin.close();
		return true;
	}
	//-------------------------------------------------------------------
	//あたり判定
	bool  Object::CheckHit(const  ML::Box2D& hit_)
	{
		ML::Rect  r = { hit_.x, hit_.y, hit_.x + hit_.w, hit_.y + hit_.h };
		//矩形がマップ外に出ていたらサイズを変更する
		ML::Rect  m = {
			this->hitbase.x,
			this->hitbase.y,
			this->hitbase.x + this->hitbase.w,
			this->hitbase.y + this->hitbase.h
		};
		if (r.left < m.left) { r.left = m.left; }
		if (r.top < m.top) { r.top = m.top; }
		if (r.right > m.right) { r.right = m.right; }
		if (r.bottom > m.bottom) { r.bottom = m.bottom; }

		//ループ範囲調整
		int sx, sy, ex, ey;
		sx = r.left / 40;
		sy = r.top / 40;
		ex = (r.right - 1) / 40;
		ey = (r.bottom - 1) / 40;

		//範囲内の障害物を探す
		for (int y = sy; y <= ey; ++y) {
			for (int x = sx; x <= ex; ++x) {
				if (1 <= this->arr[y][x]) {
					return true;
				}
			}
		}
		return false;
	}
	//-------------------------------------------------------------------
//マップ外を見せないようにカメラを位置調整する
	void  Object::AdjustCameraPos()
	{
		//カメラとマップの範囲を用意
		ML::Rect  c = {
			ge->camera2D.x,
			ge->camera2D.y,
			ge->camera2D.x + ge->camera2D.w,
			ge->camera2D.y + ge->camera2D.h };
		ML::Rect  m = {
			this->hitbase.x,
			this->hitbase.y,
			this->hitbase.x + this->hitbase.w,
			this->hitbase.y + this->hitbase.h };

		//カメラの位置を調整
		if (c.right > m.right) { ge->camera2D.x = m.right - ge->camera2D.w; }
		if (c.bottom > m.bottom) { ge->camera2D.y = m.bottom - ge->camera2D.h; }
		if (c.left < m.left) { ge->camera2D.x = m.left; }
		if (c.top < m.top) { ge->camera2D.y = m.top; }
		//マップがカメラより小さい場合
		if (this->hitbase.w < ge->camera2D.w) { ge->camera2D.x = m.left; }
		if (this->hitbase.h < ge->camera2D.h) { ge->camera2D.y = m.top; }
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