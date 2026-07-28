#pragma once
#pragma warning(disable:4996)
#pragma once
//----------------------------------------------
//共通クラス
//----------------------------------------------
#include "GameEngine_Ver3_83.h"
class BChara :public BTask
{
	//変更不可◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆
public:
	typedef shared_ptr<BChara>			SP;
	typedef	weak_ptr<BChara>			WP;
public:
	//変更可◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇
	//キャラクタ共通メンバ変数
	ML::Vec2				pos;			//位置
	ML::Vec2				moveVec;		//移動ベクトル
	ML::Box2D				hitbase;		//当たり判定
	ML::Box2D				base;			//チェック判定
	int						anim;			//アニメカウンタ
	int						cnt;			//行動カウンタ
	int						hp;				//健康値
	int						unhit;			//無敵時間
	float					speed;			//速度
	//左右の向き(2D横視点ゲーム専用)
	enum class Angle { Left, Right };
	enum class State { Idle, Atk, Run, Jump, Fall, damege };
	Angle		angle;
	State		state;
	WP			target;
	//キャラクタの行動状態フラグ
	enum class Motion {
		Unnon = -1,			//無効(使えません)
		Stand,				//停止
		Walk,				//歩行
		Attack,				//攻撃
		Jump,				//ジャンプ
		Fall,				//落下
		TakeOff,			//飛び立つ瞬間
		Landing,			//着地
		damege,				//被弾
		Lose,				//消滅
	};
	Motion		motion;			//現在フラグ
	int			animcnt;		//アニメーションカウンタ
	float		jumpPow;		//ジャンプ初速
	float		maxFallSpeed;	//落下最大速度
	float		gravity;		//フレーム単位の加算量
	float		maxSpeed;		//左右方向への移動の加算量
	float		addSpeed;		//左右方向への移動の加算量
	float		decSpeed;		//左右方向への移動の減衰量
	//キャラクタ変数に最低限の初期化を行う
	//★★メンバ変数を追加したら必ず初期化も追加する事★★
	BChara()
		:cnt(0)
		, hp(1)
		, anim(0)
		, unhit(0)
		, speed(0)
		, pos(0, 0)
		, moveVec(0, 0)
		, hitbase(0, 0, 0, 0)
		, angle(Angle::Right)
		, state(State::Idle)
		, motion(Motion::Stand)
		, jumpPow(0)
		, maxFallSpeed(0)
		, gravity(0)
		, maxSpeed(0)
		, addSpeed(0)
		, decSpeed(0)
	{
	}
	virtual	~BChara() {}
	//キャラクタ共通メソッド
	//めり込まない移動処理
	virtual void CheckMove(ML::Vec2& est_);
	//足元接触判定
	bool CheckFoot();
	//モーションを更新(変更なしの場合 false)
	bool UpdateMotion(Motion nm_);
	//接触判定
	virtual bool CheckHit(const ML::Box2D& hit_);

	//アニメーション情報構造体
	struct DrawInfo {
		ML::Box2D		draw, src;
		ML::Color		color;
	};
	//攻撃情報
	struct AtkInfo {
		int	power;			//攻撃力
		int	hit;			//命中精度
		int	element;		//攻撃の属性
	};
	virtual void Received(BChara* from_, AtkInfo at_);
};