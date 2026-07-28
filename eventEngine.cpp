//-------------------------------------------------------------------
//イベント実行エンジン
//-------------------------------------------------------------------
#include  "MyPG.h"
#include  "eventEngine.h"
#include  "EvMessage.h"
#include  "Evimg.h"
#include  "fade_io.h"

namespace  eventEngine
{
	Object::WP	  Object::instance;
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
		
		//★タスクの生成
		//イベント実行中に動くと困るものはすべて停止させる
		//未定
		return  true;
	}
	//-------------------------------------------------------------------
	//「終了」タスク消滅時に１回だけ行う処理
	bool  Object::Finalize()
	{
		//★データ＆タスク解放
		if (this->evFile.is_open()) {
			this->evFile.close();	//ファイルを閉じる
		}

		if (!ge->QuitFlag() && this->nextTaskCreate) {
			//★引き継ぎタスクの生成
		}

		return  true;
	}
	//-------------------------------------------------------------------
	//「更新」１フレーム毎に行う処理
	void  Object::UpDate()
	{
		if (!this->evFile) { this->Kill(); }	//ファイルがないなら消滅
		//新しい行を読み込み
		string lineText;
		string headerText;
		string dataText;
		while (this->ReadLine(lineText)) {
			//行を解読
			string::size_type	t = lineText.find(">");
			headerText = lineText.substr(0, t);
			dataText = lineText.substr(t + 1);
			//ヘッダ名に対応したいイベント処理を行う
			bool rtv = this->Execute(headerText, dataText);
			//イベント処理失敗もしくは自身の状態がアクティブでなくなっていた場合ループを抜ける
			if (false == rtv || BTask::State::Active != this->CheckState()) {
				break;
			}
		}
	}
	//-------------------------------------------------------------------
	//「２Ｄ描画」１フレーム毎に行う処理
	void  Object::Render2D_AF()
	{
	}
	//-------------------------------------------------------------------
	//イベント実行エンジンを生成する
	//すでにイベント実行エンジンが存在する場合、生成は失敗する
	Object::SP	Object::Create_Mutex()
	{
		//新規作成が更新化の判別
		if (auto p = instance.lock()) {
			return nullptr;	//既に存在する
		}
		else {
			p = Object::Create(true);
			instance = p;
			return p;
		}
	}
	//-------------------------------------------------------------------
	//イベントファイル名を登録＆イベント開始
	bool Object::Set(const string& fPath)
	{
		//今処理中にファイルを閉じる
		if (this->evFile.is_open()) {
			this->evFile.close();
		}
		//イベントファイルの読み込み
		this->evFile.open(fPath);
		//ファイルが開けない(失敗)
		if (!this->evFile) {
			return false;
		}
		return true;
	}
	//--------------------------------------------------------------
	//一行読み込み
	bool Object::ReadLine(string& lineT_)
	{
		//一行読み込み
		bool rtv = false;
		while (getline(this->evFile, lineT_))
		{
			//整合性チェックを行う
			//行内に空白(全角空白)以外の文字がない
			if (string::npos == lineT_.find_first_not_of(" 　")) { continue; }
			//さいしょのもじが/の場合、コメントとみなす
			if ('/' == lineT_.at(0)) { continue; }
			//ヘッダ名とデータの境目である>含まれていない
			if (string::npos == lineT_.find(">")) { continue; }
			//整合性チェック終了
			rtv = true;			//有効な行とみなす
			break;
		}
		return rtv;
	}
	//-----------------------------------------------------------------
	//ヘッダに対応した処理を行う
	bool Object::Execute(string& hs_, string& ds_)
	{
		//デリミタ(区切り記号)削除(細かい文法チェックはしてない)
		string::size_type t;
		while ((t = ds_.find_first_of("(,);")) != string::npos) {
			ds_[t] = ' ';
		}
		//
		stringstream ss;
		ss << ds_;
		//イベント終了
		if (hs_ == "end") {
			this->Kill();
		}
		//メッセージ表示
		else if (hs_ == "msg") { Ev_Message::Object::CreateOrReset(ss); }
		//画像読み込み＆表示
		else if (hs_ == "evimg") { evimg::Object::CreateOrReset(ss); }
		//条件分岐
		else if (hs_ == "if") { this->If(ss); }
		//イベントフラグデータ変更
		else if (hs_ == "flag") { this->EventFlag(ss); }
		//フェードイン＆フェードアウト
		else if (hs_ == "fade_io") { fadeInOut::Object::CreateOrFadeIN(ss); }
		//画像を読み込み＆入れ替え
		else if (hs_ == "img") { this->Image(ss); }
		//イベントファイルの再選択
		else if (hs_ == "fileset") { this->FileSet(ss); }
		//ラベル
		else if (hs_ == "label") {}
		else {
			return false;
		}
		return true;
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