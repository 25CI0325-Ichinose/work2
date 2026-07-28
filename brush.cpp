//-------------------------------------------------------------------
//マップ
//-------------------------------------------------------------------
#include  "MyPG.h"
#include  "brush.h"

namespace  brush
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

		//★データ初期化
		this->render2D_Priority[1] = 0.7f;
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
		for (int c = 0; c < (24 * 13); c++) {
			int x = (c % 24);
			int y = (c / 24);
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
		this->ZS.reset();

		if (!ge->QuitFlag() && this->nextTaskCreate) {
			//★引き継ぎタスクの生成
		}

		return  true;
	}
	//-------------------------------------------------------------------
	//「更新」１フレーム毎に行う処理
	void  Object::UpDate()
	{
	}
	//-------------------------------------------------------------------
	//「２Ｄ描画」１フレーム毎に行う処理
	void  Object::Render2D_AF()
	{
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
		for (int y = 0; y < this->sizeY; y++) {
			for (int x = 0; x < this->sizeX; x++) {
				ML::Box2D draw(0, 0, 40, 40);
				int chip = this->arr[y][x];
				draw.Offset(x * 40, y * 40);
				//スクロール対応
				draw.Offset(-ge->camera2D.x, -ge->camera2D.y);
				this->ZS->Draw(draw, this->chip[chip]);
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
		this->ZS = DG::Image::Create(chipFilePath);
		//
		fin >> this->sizeX >> this->sizeY;
		this->hitbase = ML::Box2D(0, 0, this->sizeX * 32, this->sizeY * 32);

		//
		for (int y = 0; y < this->sizeY; y++) {
			for (int x = 0; x < this->sizeX; x++) {
				fin >> this->arr[y][x];
			}
		}
		fin.close();
		return true;
	}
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