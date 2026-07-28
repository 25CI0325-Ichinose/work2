//-----------------------------------------------------------------
//イベント実行エンジンのシステム制御系メソッド
//-----------------------------------------------------------------
#include  "MyPG.h"
#include  "eventEngine.h"

namespace eventEngine {
	//イベントフラグのデータ書き換え
	bool Object::EventFlag(stringstream& ss_)
	{
		string	flagName;
		string	sign;
		float	value;
		ss_ >> flagName >> sign >> value;
		if (sign == "=") { ge->evflags[flagName] = value; }
		else if (sign == "+") { ge->evflags[flagName] += value; }
		else if (sign == "-") { ge->evflags[flagName] -= value; }
		else { return false; }
		return true;
	}
	bool Object::If(stringstream& ss_)
	{
		//パラメータから対象を得る
		string flagKind;
		ss_ >> flagKind;
		bool flag = false;
		string labelName;
		//イベントフラグを対象とする場合
		if (flagKind == "ev_flag") {
			string flagName;
			string sign;
			float value;
			ss_ >> flagName >> sign >> value >> labelName;
			//比較
			if (sign == "==") { flag = ge->evflags[flagName] == value; }
			else if (sign == ">") { flag = ge->evflags[flagName] > value; }
			else if (sign == "<") { flag = ge->evflags[flagName] < value; }
			else { return false; }
		}
		//キャラクタのパラメータを対象とする場合
		else if (flagKind == "charaParam") {
			//未実装
		}
		//環境変数を対象とする場合
		else if (flagKind == "System") {
			//未実装
		}
		if (true == flag) {
			//読み込み位置をファイルの先頭へ戻す
			this->evFile.seekg(0, ios_base::beg);
			//一行読み込みを繰り返す
			string		lt;
			while (this->ReadLine(lt)) {
				//行を解読
				string::size_type t = lt.find(">");
				string	headerStr = lt.substr(0, t);
				string	dataStr = lt.substr(t + 1);
				if ("label" == headerStr) {		//読み込んだ行がラベル
					stringstream ss;
					ss << dataStr;
					string labelName2;
					ss >> labelName2;
					if (labelName == labelName2) {	//ラベル名が一致
						break;
					}
				}
			}
		}
		return true;
	}

	bool Object::Image(stringstream& ss_)
	{
		string OffScreenName;
		string filePath;
		ss_ >> OffScreenName >> filePath;
		DG::Image::SP	img = DG::ImageManager::Get(OffScreenName);
		if (nullptr != img) {
			//対象の画像が存在する場合
			img->ReLoad(filePath);	//画像を入れ替え
		}
		//イベント処理上から、画像を新規読み込みさせる場合(現状は必要ない)
		else {
			img = DG::Image::Create(filePath);
			DG::ImageManager::Set(OffScreenName, img);
		}
		return true;
	}
	//イベントファイルの再選択
	bool Object::FileSet(stringstream& ss_) {
		string filePath;
		ss_ >> filePath;
		return this->Set(filePath);
	}

}//namespace EventEngine{に対応する閉じカッコ