//-------------------------------------------------------------------
//
//-------------------------------------------------------------------
#include  "MyPG.h"
#include  "player.h"
#include  "GRmap.h"
#include  "NPC.h"
#include  "Enemy.h"

namespace  player
{
	Resource::WP  Resource::instance;
	//-------------------------------------------------------------------
	//リソースの初期化
	bool  Resource::Initialize()
	{
		this->Idle = DG::Image::Create("./data/Chara/待機.png");
		this->Run = DG::Image::Create("./data/Chara/走る.png");
		this->Jump = DG::Image::Create("./data/Chara/ジャンプ.png");
		this->Fall = DG::Image::Create("./data/Chara/落下.png");
		this->damege = DG::Image::Create("./data/Chara/被弾.png");
		this->Atk = DG::Image::Create("./data/Chara/攻撃1.png");
		this->door = DG::Image::Create("./data/image/tobira.png");
		return true;
	}
	//-------------------------------------------------------------------
	//リソースの解放
	bool  Resource::Finalize()
	{
		this->Idle.reset();
		this->Run.reset();
		this->Jump.reset();
		this->Fall.reset();
		this->damege.reset();
		this->Atk.reset();
		this->door.reset();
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
		this->hitbase = ML::Box2D(-48, -165, 96, 330);
		this->angle = Angle::Right;
		this->ctrl = ge->in1;
		this->hp = 1;
		this->motion = Motion::Stand;			//キャラクタ初期状態
		this->maxSpeed = 8.0f;					//最大移動速度(横)
		this->addSpeed = 1.0f;					//歩行加速度
		this->decSpeed = 0.5f;					//接地状態の時の速度減衰量
		this->maxFallSpeed = 10.0f;				//最大落下速度
		this->jumpPow = -10.0f;					//ジャンプ力(初速)
		this->gravity = ML::Gravity(32) * 5;	//重力加速度＆時間速度による加算量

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
		//思考＆状況判断(ステータス決定)
		this->Think();
		//モーションに対応した処理
		this->Move();
		//めり込まない移動処理
		ML::Vec2 est = this->moveVec;
		this->CheckMove(est);
		this->pos += est;
		auto   map = ge->GetTask<GR::Object>(GR::defGroupName, GR::defName);
		if (map) {
			map->AdjustCameraPos();
		}
		if (this->pos.x <= 30) {
			this->pos.x = 30;
		}
		if (this->pos.x >= 5970) {
			this->pos.x = 5970;
		}
		//当たり判定
		{
			ML::Box2D me = this->hitbase.OffsetCopy(this->pos);
			auto TM = ge->GetTasks<BChara>("本編","アイテム");
			for (auto it = TM->begin(); it != TM->end(); it++) {
				//相手に接触有無を確認させる
				if ((*it)->CheckHit(me)) {
					//相手にダメージの処理を行わせる
					BChara::AtkInfo at = { 0, 0, 0 };
					(*it)->Received(this, at);
					break;
				}
			}
		}
	}
	//-------------------------------------------------------------------
	//「２Ｄ描画」１フレーム毎に行う処理
	void  Object::Render2D_AF()
	{
		BChara::DrawInfo  di = this->anim();
		di.draw.Offset(this->pos);
		//スクロール対応
		di.draw.Offset(-ge->camera2D.x, -ge->camera2D.y);
		if (state == State::Idle) {
			this->res->Idle->Draw(di.draw, di.src);
		}
		if (state == State::Run) {
			this->res->Run->Draw(di.draw, di.src);
		}
		if (state == State::Jump) {
			this->res->Jump->Draw(di.draw, di.src);
		}
		if (state == State::Fall) {
			this->res->Fall->Draw(di.draw, di.src);
		}
		if (state == State::Atk) {
			this->res->Atk->Draw(di.draw, di.src);
		}
		if (state == State::damege) {
			if (this->unhit > 0) {
				if ((this->unhit / 4) % 2 == 0) {
					return;
				}
			}
			this->res->damege->Draw(di.draw, di.src);
		}
		ge->camera2D.x = (this->pos.x - ge->camera2D.w / 2) + 500;
		ge->camera2D.y = (this->pos.y - ge->camera2D.h / 2) + 500;
	}
	//--------------------------------------------------------------------
	//思考＆状況判断　モーション決定
	void  Object::Think()
	{
		auto EM = ge->GetTasks<BChara>("本編", "敵");
		auto  npc = ge->GetTask<npc::Object>("NPC", "NPC");
		ML::Box2D me = this->hitbase.OffsetCopy(this->pos);
		auto  inp = this->ctrl->GetState();
		/*float diff = EM->pos.x - pos.x;
		float dx = abs(diff);*/
		BChara::Motion  nm = this->motion;	//とりあえず今の状態を指定

		//思考（入力）や状況に応じてモーションを変更する事を目的としている。
		//モーションの変更以外の処理は行わない
		switch (nm) {
		case  Motion::Stand:		//立っている
			if (state == State::Idle) {
				/*if (inp.LStick.BL.on && !npc->msg) { nm = Motion::Walk; state = State::Run; }
				if (inp.LStick.BR.on && !npc->msg) { nm = Motion::Walk; state = State::Run; }*/
				/*if (inp.B1.down) { nm = Motion::Jump; state = State::Jump; }
				if (inp.ST.down) { nm = Motion::Attack; state = State::Atk; }*/
				/*if (dx > 0 && dx >= 300) { nm = Motion::Walk;state = State::Run; }*/
				//if (dx < 150) { nm = Motion::Jump;	state = State::Jump; }
				for (auto it = EM->begin(); it != EM->end(); it++) {
					ML::Box2D you = (*it)->base.OffsetCopy((*it)->pos);
					if (!(*it)->CheckHit(me)) {
						{ nm = Motion::Walk; state = State::Run; }
					}
				}
				if (this->CheckFoot() == false) { nm = Motion::Fall; }//足元 障害　無し
			}
			break;
		case  Motion::Walk:			//歩いている
			if (state == State::Run) {
				/*if (inp.LStick.BL.off && inp.LStick.BR.off) { nm = Motion::Stand; state = State::Idle; }*/
				/*if (dx < 300) { nm = Motion::Stand; state = State::Idle; }*/
				for (auto it = EM->begin(); it != EM->end(); it++) {
					ML::Box2D you = (*it)->base.OffsetCopy((*it)->pos);
					if ((*it)->CheckHit(me)) {
						{ nm = Motion::Stand; state = State::Idle; }
					}
				}
			}
			break;
		case  Motion::Jump:			//上昇中
			if (this->moveVec.y >= 0) { nm = Motion::Fall; state = State::Fall; }
			break;
		case  Motion::Fall:			//落下中
			if (this->CheckFoot() == true) {
				nm = Motion::Landing;
				state = State::Fall;
			}
			break;
		case  Motion::Attack:		//攻撃中
			if (inp.ST.off) {
				nm = Motion::Stand;
				state = State::Idle;
			}
			break;
		case  Motion::TakeOff:		//飛び立ち
			break;
		case  Motion::Landing:		//着地
			if (this->cnt >= 3) {
				nm = Motion::Walk;
				state = State::Run;
			}
			break;
		case Motion::damege:		//被弾
			if (this->cnt >= 12 && this->CheckFoot() == true)
			{
				nm = Motion::Stand;
				state = State::Idle;
			}
			break;
		}
		//モーション更新
		this->UpdateMotion(nm);
	}
	//-----------------------------------------------------------------------------
	//モーションに対応した処理
	//(モーションは変更しない）
	void  Object::Move()
	{
		auto EM = ge->GetTask<BChara>("本編", "敵");
		auto  inp = this->ctrl->GetState();
		float diff = EM->pos.x - pos.x;
		float dx = abs(diff);
		BChara::Motion  nm = this->motion;	//とりあえず今の状態を指定
		//重力加速
		switch (this->motion) {
		default:
			//上昇中もしくは足元に地面が無い
			if (this->moveVec.y < 0 ||
				this->CheckFoot() == false) {
				//this->moveVec.y = 1.0f;//仮処理
				this->moveVec.y = min(this->moveVec.y + this->gravity,
					this->maxFallSpeed);
			}
			//地面に接触している
			else {
				this->moveVec.y = 0.0f;
			}
			break;
			//重力加速を無効化する必要があるモーションは下にcaseを書く（現在対象無し）
		case Motion::Unnon:	break;
		}

		//移動速度減衰
		switch (this->motion) {
		default:
			if (this->moveVec.x < 0) {
				this->moveVec.x = min(this->moveVec.x + this->decSpeed, 0);
			}
			else {
				this->moveVec.x = max(this->moveVec.x - this->decSpeed, 0);
			}
			break;
			//移動速度減衰を無効化する必要があるモーションは下にcaseを書く
		case Motion::damege:
		case Motion::Unnon:	break;
		}
		//-----------------------------------------------------------------
		//モーション毎に固有の処理
		switch (this->motion) {
		case  Motion::Stand:	//立っている
			break;
		case  Motion::Walk:		//歩いている
			/*if (diff < 0) {
				this->angle = Angle::Left;
				this->moveVec.x = -this->maxSpeed;
			}*/
			if (dx > 100) {
				this->angle = Angle::Right;
				this->moveVec.x = this->maxSpeed;

			}
			break;
		case  Motion::Fall:		//落下中
			if (dx > 0) {
				this->moveVec.x = this->maxSpeed;
			}
			/*if (diff < 0) {
				this->moveVec.x = -this->maxSpeed;

			}*/
			break;
		case  Motion::Jump:		//上昇中
			if (this->cnt == 0) {
				this->moveVec.y = this->jumpPow;	//初速設定
			}
			if (dx > 0) {
				this->moveVec.x = this->maxSpeed;
			}
			/*if (diff < 0) {
				this->angle = Angle::Left;
				this->moveVec.x = -this->maxSpeed;
			}*/
			break;
		case  Motion::Attack:	//攻撃中
				break;
		case Motion::damege:	//被弾
			break;
		}
	}
	//-----------------------------------------------------------------------------
	//アニメーション制御
	BChara::DrawInfo  Object::anim()
	{
		ML::Color  defColor(1, 1, 1, 1);
		BChara::DrawInfo imageTable[] = {
			//draw							src
			//待機---------------------------------------------------------------------------
			{ ML::Box2D(-180, -165, 380, 330), ML::Box2D(0, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 380, 330), ML::Box2D(120, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 380, 330), ML::Box2D(240, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 380, 330), ML::Box2D(360, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 380, 330), ML::Box2D(480, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 380, 330), ML::Box2D(600, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 380, 330), ML::Box2D(720, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 380, 330), ML::Box2D(840, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 380, 330), ML::Box2D(960, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 380, 330), ML::Box2D(1080, 0, 120, 80), defColor },
			//-------------------------------------------------------------------------------
			//歩行---------------------------------------------------------------------------
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(0, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(120, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(240, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(360, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(480, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(600, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(720, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(840, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(960, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(1080, 0, 120, 80), defColor },
			//-------------------------------------------------------------------------------
			//ジャンプ------------------------------------------------------------------------
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(0, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(120, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(240, 0, 120, 80), defColor },
			//-------------------------------------------------------------------------------
			//落下----------------------------------------------------------------------------
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(0, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(120, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(240, 0, 120, 80), defColor },
			//被弾----------------------------------------------------------------------------
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(0, 0, 120, 80), defColor},
			//--------------------------------------------------------------------------------
			//攻撃
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(0, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(120, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(240, 0, 120, 80), defColor },
			{ ML::Box2D(-180, -165, 360, 330), ML::Box2D(360, 0, 120, 80), defColor },
		};
		BChara::DrawInfo  rtv;
		int  work;
		switch (this->motion) {
		default:		rtv = imageTable[0];	break;
			//	ジャンプ------------------------------------------------------------------------
		case  Motion::Jump:
			if (state == State::Jump) {
				work = this->animcnt / 3;
				work %= 3;
				rtv = imageTable[work + 20];
			}	break;
			//	停止----------------------------------------------------------------------------
		case  Motion::Stand:
			if (state == State::Idle) {
				work = this->animcnt / 10;
				work %= 10;
				rtv = imageTable[work];
			}
			break;
			//	歩行----------------------------------------------------------------------------
		case  Motion::Walk:
			if (state == State::Run) {
				work = this->animcnt / 8;
				work %= 10;
				rtv = imageTable[work + 10];
			}
			break;
			//	落下----------------------------------------------------------------------------
		case  Motion::Fall:
			if (state == State::Fall) {
				work = this->animcnt / 3;
				work %= 3;
				rtv = imageTable[work + 23];
			}
			break;
			//攻撃-----------------------------------------------------------------------
		case Motion::Attack:
			if (state == State::Atk) {
				work = this->animcnt / 6;
				work %= 4;
				auto EM = ge->GetTasks<enemy::Object>("本編", "敵");
				auto PL = ge->GetTask<player::Object>("本編", "プレイヤー");
				ML::Box2D me = this->hitbase.OffsetCopy(this->pos);
				for (auto it = EM->begin(); it != EM->end(); it++) {
					ML::Box2D you = (*it)->hitbase.OffsetCopy((*it)->pos);
					if (you.Hit(me)) {
						(*it)->pos.x += 4;
						(*it)->pos.y -= 9;
						AddItem(ItemID::star);
					}
				}
				rtv = imageTable[work + 26];
			}
			break;
		case Motion::Landing:
			if (state == State::Fall) {
				work = this->animcnt / 3;
				work %= 3;
				rtv = imageTable[work + 23];
			}
			break;
		case Motion::damege:
			if (state == State::damege) {
				rtv = imageTable[26];
				break;
			}
		}
		//	向きに応じて画像を左右反転する
		if (Angle::Left == this->angle) {
			rtv.draw.x = -rtv.draw.x;
			rtv.draw.w = -rtv.draw.w;
		}
		return rtv;
	}

	//接触時の応答処理
	void Object::Received(BChara* from_, AtkInfo at_)
	{
		if (this->unhit > 0) {
			return; //無敵時間中はダメージを受けない
		}	
		this->unhit = 90;
		this->hp -= at_.power;	//仮処理	
		if (this->hp <= 0) {
			this->pos.x = 50;
		}
		if (this->pos.x > from_->pos.x) {
			this->moveVec = ML::Vec2(+4, -9);
		}
		else {
			this->moveVec = ML::Vec2(-4, -9);
		}
		this->UpdateMotion(Motion::damege);
		state = State::damege;
		//from_攻撃してきた相手、カウンターなどで逆にダメージを与えたいときに使う
	}
	void Object::AddItem(ItemID item)
	{
		inventory.push_back(item);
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