//-------------------------------------------------------------------
//敵
//-------------------------------------------------------------------
#include  "MyPG.h"
#include  "Enemy.h"
#include  "player.h"

namespace  enemy
{
	Resource::WP  Resource::instance;
	//-------------------------------------------------------------------
	//リソースの初期化
	bool  Resource::Initialize()
	{
		this->Idle = DG::Image::Create("./data/enemy/Skeleton/Idledie.png");
		this->Walk = DG::Image::Create("./data/enemy/Skeleton/walk.png");
		this->Atk = DG::Image::Create("./data/enemy/Skeleton/atk.png");
		this->life = DG::Image::Create("./data/enemy/Skeleton/die.png");
		return true;
	}
	//-------------------------------------------------------------------
	//リソースの解放
	bool  Resource::Finalize()
	{
		this->Idle.reset();
		this->Walk.reset();
		this->Atk.reset();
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
		this->state = State::Idle;
		this->render2D_Priority[1] = 0.4f;
		this->hitbase = ML::Box2D(-64, -64, 128, 128);
		this->base = ML::Box2D(-300, -100, 600, 200);
		this->hp = 5;
		this->pos.x = 1500;
		this->pos.y = 830;
		this->speed = 3.0f;
		this->left = false;
		this->velo = ML::Vec2(0, 0);
		this->patrolLeft = 1500;
		this->patrolRight = 5500;
		this->patrolRightMove = true;
		this->life = true;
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
		if (this->cnt >= 10)
		{
			cnt = 0;

			if (state == State::life)
			{
				// 起き上がりアニメ
				if (anim < 12)
				{
					anim++;
				}
			}
			else
			{
				anim++;

				if (anim >= 10)
				{
					anim = 0;
				}
			}
		}
		this->velo.y += 0.5f;
		if (this->velo.y > 15)
		{
			this->velo.y = 15;
		}
		this->pos += this->velo;

		if(this->pos.y > 790)
		{
			pos.y = 790;

			velo.y = 0;
		}
		auto PL = ge->GetTask<player::Object>("プレイヤー", "Shadow");
		Updata(PL->pos);
	}
	//-------------------------------------------------------------------
	//「２Ｄ描画」１フレーム毎に行う処理
	void  Object::Render2D_AF()
	{
		ML::Box2D draw(-128, -96, 256, 192);
		draw.Offset(this->pos);
		draw.Offset(-ge->camera2D.x, -ge->camera2D.y);
		ML::Box2D src(96 * (anim % 10), 0, 96, 64);
		ML::Box2D src1(96 * (12 - (anim % 13)), 0, 96, 64);
		ML::Box2D src2(0, 0, 96, 64);
		if (left)
		{
			draw.x += draw.w;
			draw.w = -draw.w;
		}
		switch (state)
		{
		case State::Idle:
				this->res->Idle->Draw(draw, src2);
			break;
		case State::Chase:
				this->res->Walk->Draw(draw, src);
			break;
		case State::from:
				this->res->Walk->Draw(draw, src);
			break;
		case State::Atk:
				this->res->Atk->Draw(draw, src);
			break;
		case State::life:
			if (this->life == true) {
				this->res->life->Draw(draw, src1);
			}
		}
	}

	void Object::Updata(const ML::Vec2& playerPos)
	{
		switch (state) {
		case State::Idle:
			UpdataIdle(playerPos);
			break;
		case State::from:
			Updatafrom(playerPos);
			break;
		case State::Chase:
			UpdataChase(playerPos);
			break;
		case State::Atk:
			UpdataAtk(playerPos);
			break;
		case State::life:
			Updatalife(playerPos);
		}
	}

	void Object::UpdataIdle(const ML::Vec2& playerPos)
	{
		ML::Vec2 dir =
			playerPos - pos;

		float dist = dir.Length();

		if (dir.x < 0)
		{
			left = true;
		}
		else
		{
			left = false;
		}

		if (dist < 300)
		{
			state = State::life;
			this->cnt = 0;
			this->anim = 0;
		}
	}

	void Object::UpdataChase(const ML::Vec2& playerPos)
	{
		ML::Vec2 dir =
			playerPos - pos;

		float dist = dir.Length();

		dir = dir.Normalize();

		if (dir.x < 0)
		{
			left = true;
		}
		else
		{
			left = false;
		}

		pos.x += dir.x * speed;

		if (dist < 120)
		{
			state = State::Atk;
		}

		if (dist > 300)
		{
			state = State::from;
		}
	}

	void Object::UpdataAtk(const ML::Vec2& playerPos)
	{
		ML::Vec2 dir =
			playerPos - pos;

		float dist = dir.Length();
		ML::Box2D me = this->hitbase.OffsetCopy(this->pos);
		auto PL = ge->GetTasks<BChara>("プレイヤー", "Shadow");
		for (auto it = PL->begin(); it != PL->end(); it++) {
			//相手に接触の有無を確認させる
			if ((*it)->CheckHit(me)) {
				//相手にダメージの処理を行わせる
				BChara::AtkInfo at = { 1, 0, 0 };
				(*it)->Received(this, at);
				break;
			}
		}
		if (dir.x < 0)
		{
			left = true;
		}
		else
		{
			left = false;
		}

		if (dist > 70)
		{
			state = State::from;
		}
	}

	void Object::Updatafrom(const ML::Vec2& playerPos)
	{
		// 巡回移動
		if (patrolRightMove)
		{
			pos.x += speed;

			left = false;

			if (pos.x >= patrolRight)
			{
				patrolRightMove = false;
			}
		}
		else
		{
			pos.x -= speed;

			left = true;

			if (pos.x <= patrolLeft)
			{
				patrolRightMove = true;
			}
		}

		// プレイヤー発見
		ML::Vec2 dir =
			playerPos - pos;

		float dist = dir.Length();

		if (dist < 300)
		{
			state = State::Chase;
		}
	}
	void Object::Updatalife(const ML::Vec2& playerPos)
	{
		ML::Vec2 dir =
			playerPos - pos;
		float dist = dir.Length();
		if (this->anim >= 12)
		{
			state = State::Chase;
			this->anim = 0;
			this->cnt = 0;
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