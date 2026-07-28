#pragma warning(disable:4996)
#pragma once
//-------------------------------------------------------------------
//敵
//-------------------------------------------------------------------
#include "BChara.h"

namespace  enemy
{
	//タスクに割り当てるグループ名と固有名
	const  string  defGroupName("本編");	//グループ名
	const  string  defName("敵");	//タスク名
	//-------------------------------------------------------------------
	class  Resource : public BResource
	{
		bool  Initialize()	override;
		bool  Finalize()	override;
		Resource();
	public:
		~Resource();
		typedef  shared_ptr<Resource>	SP;
		typedef  weak_ptr<Resource>		WP;
		static   WP  instance;
		static  Resource::SP  Create();
		//共有する変数はここに追加する
		DG::Image::SP				Idle,Atk,Walk,life;
	};
	//-------------------------------------------------------------------
	class  Object : public  BChara
	{
	//変更不可◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆◆
	public:
		virtual  ~Object();
		typedef  shared_ptr<Object>		SP;
		typedef  weak_ptr<Object>		WP;
		//生成窓口 引数はtrueでタスクシステムへ自動登録
		static  Object::SP  Create(bool flagGameEnginePushBack_);
		Resource::SP	res;
	private:
		Object();
		bool  B_Initialize();
		bool  B_Finalize();
		bool  Initialize();	//「初期化」タスク生成時に１回だけ行う処理
		void  UpDate()			override;//「実行」１フレーム毎に行う処理
		void  Render2D_AF()		override;//「2D描画」１フレーム毎に行う処理
		bool  Finalize();		//「終了」タスク消滅時に１回だけ行う処理
	//変更可◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇◇
	public:
		enum class State { Idle, Atk, Chase, from, life, die };
		State		state;
		//追加したい変数・メソッドはここに追加する
		ML::Vec2		velo;
		float			patrolLeft;
		float			patrolRight;
		bool			left;
		bool			patrolRightMove;
		bool			life;

		void	Updata(const ML::Vec2& playerPos);
		void	UpdataIdle(const ML::Vec2& playerPos);
		void	UpdataAtk(const ML::Vec2& playerPos);
		void	UpdataChase(const ML::Vec2& playerPos);
		void	Updatafrom(const ML::Vec2& playerPos);
		void	Updatalife(const ML::Vec2& playerPos);
	};
}