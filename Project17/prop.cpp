//==================================================================================
//
// 小物配置 [prop.cpp]
// Author : Nagate
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "prop.h"
#include "manager.h"
#include "renderer.h"
#include "item.h"
#include "wall.h"
#include "field.h"
#include "texture.h"
#include "object_ball.h"
#include "object_cube.h"
#include <fstream>
#include <iomanip>
#include <sstream>
#include <cstdlib>

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define MAX_FILE	32			// 読み込めるファイル名の最大数


//==================================================================================
// コンストラクタ
//==================================================================================
CProp::CProp()
{
	memset(m_pObjectX, 0, sizeof(m_pObjectX));
	m_nNumModel = 0;
	m_nCntModel = 0;
	m_nCountDeath = 0;
}

//==================================================================================
// デストラクタ
//==================================================================================
CProp::~CProp()
{
}

//==================================================================================
// 読み込んだプロップ配置データを解除
//==================================================================================
void CProp::Unload(void)
{
    m_vpBall.clear();
    m_vpCube.clear();
    m_vpField.clear();
    m_vpWall.clear();
}

//==================================================================================
// ファイルロード
//==================================================================================
void CProp::Load(const char* cpFilePath)
{
    // 指定されたファイルを開き、PROP_SCRIPT行を見つけたら本体の解析へ渡す。
    std::ifstream readfile(cpFilePath); // 入力ファイル
    if (!readfile.is_open()) return; // ファイルを開けなければ読み込みを中止

    std::string line; // 現在読み込んでいる1行
    while (std::getline(readfile, line))
    {
        std::istringstream tokens(line); // 開始キーワードを調べる行ストリーム
        std::string token; // 開始キーワード
        if (tokens >> token && token == "PROP_SCRIPT") // スクリプト開始行を見つけたら本体を解析
        {
            LoadProp(readfile);
            return;
        }
    }
}

//==================================================================================
// マップのモデル情報と配置データ読み込む
//==================================================================================
void CProp::LoadProp(std::istream& readfile)
{
    typedef PROP_MODEL_INFO ModelInfo;                         // モデル情報構造体の短縮名
    CTexture* pTexture = CManager::GetManager()->GetTexture(); // 壁・床のテクスチャ取得元
    std::string line;                                          // 現在読み込んでいる1行
    std::vector<std::string> values; // コメント除去後の項目一覧

    // 1行を項目ごとに分割する。#以降はコメントとして捨て、=記号も解析対象から外す。
    const auto readTokens = [](const std::string& source, std::vector<std::string>& result) // 行を項目に分ける処理
    {
        std::string content = source;                   // コメント除去前の行
        const size_t comment = content.find('#');       // コメント記号の位置

        if (comment != std::string::npos) content.erase(comment); // コメント記号があるか判定

        std::istringstream stream(content);     // 行を空白区切りで読むストリーム
        std::string value;                      // 分割中の項目文字列

        result.clear();

        while (stream >> value) if (value != "=") result.push_back(value); // =以外の文字列を項目として保存
    };

    while (std::getline(readfile, line))
    {
        readTokens(line, values);

        if (values.empty()) continue;           // 空行またはコメント行を読み飛ばす

        const std::string command = values[0];  // 現在行の先頭キーワード

        if (command == "END_SCRIPT")            // スクリプト終端で読み込み終了
        {
            if (m_nNumModel == 0) m_nNumModel = static_cast<int>(m_vModelInfo.size()); // モデル数が未設定か判定
            return;
        }

        // モデル定義数
        if (command == "NUM_MODEL" && values.size() >= 2) // モデル数の設定行か判定
        {
            m_nNumModel = std::atoi(values[1].c_str());
            continue;
        }

        // SET_BALLFILE / SET_CUBEFILE: モデル定義を読み、パス・サイズ・種別・登録順番号を保存する。
        const bool ballDefinition = command == "SET_BALLFILE";      // 球モデル定義行かどうか
        const bool cubeDefinition = command == "SET_CUBEFILE";      // キューブモデル定義行かどうか

        if (ballDefinition || cubeDefinition) // 新形式のモデル定義ブロックか判定
        {
            ModelInfo info = {}; // 読み込んだモデル情報
            info.index = static_cast<int>(m_vModelInfo.size());
            info.size = D3DXVECTOR2(0.0f, 0.0f);
            info.type = ballDefinition ? ModelInfo::MODEL_BALL : ModelInfo::MODEL_CUBE;

            // 対応するEND_BALLFILE / END_CUBEFILEまで、モデル定義ブロックを読み進める。
            const std::string endToken = ballDefinition ? "END_BALLFILE" : "END_CUBEFILE"; // モデル定義ブロックの終端語

            while (std::getline(readfile, line))
            {
                readTokens(line, values);
                if (values.empty()) continue;           // 空行またはコメント行を読み飛ばす
                if (values[0] == endToken) break;       // モデル定義ブロックの終端か判定

                // MODEL_FILENAME: 登録するモデルファイルのパス。
                if (values[0] == "MODEL_FILENAME" && values.size() >= 2) // モデルファイル名の項目か判定
                    info.path = values[1];

                // SIZE / SEZE: モデル別サイズ。値が1つなら縦横に同じ値を設定する。
                else if ((values[0] == "SIZE" || values[0] == "SEZE") && values.size() >= 2) // モデルサイズの項目か判定
                {
                    info.size.x = static_cast<float>(std::atof(values[1].c_str()));
                    info.size.y = values.size() >= 3 ? static_cast<float>(std::atof(values[2].c_str())) : info.size.x;
                }
            }
            if (!info.path.empty()) // モデルパスを取得できたか判定
            {
                m_vModelFileNames.push_back(info.path);
                m_vModelInfo.push_back(info);
            }
            continue;
        }

        // 旧形式のLOAD_MODELFILEも読み込み、旧マップとの互換性を保つ。
        if (command == "MODEL_FILENAME" && values.size() >= 2) // 旧形式のモデルパス項目か判定
        {
            ModelInfo info = {}; // 読み込んだモデル情報
            info.index = static_cast<int>(m_vModelInfo.size());
            info.path = values[1];
            info.size = D3DXVECTOR2(0.0f, 0.0f);
            info.type = ModelInfo::MODEL_UNKNOWN;
            m_vModelFileNames.push_back(info.path);
            m_vModelInfo.push_back(info);
            continue;
        }

        // SET_BALLOBJECT / SET_BOXOBJECT / SET_WALL / SET_FIELDを判定し、配置ブロックを読み込む。
        const bool isBall = command == "SET_BALLOBJECT";            // 球配置ブロックかどうか
        const bool isCube = command == "SET_BOXOBJECT";             // キューブ配置ブロックかどうか
        const bool isWall = command == "SET_WALL";                  // 壁配置ブロックかどうか
        const bool isField = command == "SET_FIELD";                // 床配置ブロックかどうか
        if (!isBall && !isCube && !isWall && !isField) continue;    // 未対応の配置ブロックなら読み飛ばす

        // 各配置ブロックの終端キーワード。ここまでに読んだ値からオブジェクトを作る。
        const std::string endToken = isBall ? "END_BALLOBJECT" : isCube ? "END_BOXOBJECT" : isWall ? "END_WALLSET" : "END_FIELDSET"; // 配置ブロックの終端語
        // MODELNUMBER/TEXID/POS/ROT/SIZEを一時保持し、ブロックの解析後に生成処理へ渡す。
        int modelIndex = 0;             // 配置するモデル番号
        int textureIndex = 0;           // 壁・床に使うテクスチャ番号
        D3DXVECTOR3 pos(0.0f, 0.0f, 0.0f), rot(0.0f, 0.0f, 0.0f), size3(0.0f, 0.0f, 0.0f); // 配置位置・回転・3次元サイズ
        D3DXVECTOR2 size2(0.0f, 0.0f);  // キューブの横幅と縦幅
        float ballSize = 100.0f;        // 球の半径

        while (std::getline(readfile, line))
        {
            readTokens(line, values);

            if (values.empty()) continue; // 空行またはコメント行を読み飛ばす

            if (values[0] == endToken) break; // モデル定義ブロックの終端か判定

            // MODELNUMBER: モデル定義の登録順番号
            if (values[0] == "MODELNUMBER" && values.size() >= 2)
            {
                modelIndex = std::atoi(values[1].c_str()); // 配置モデル番号の項目か判定
            }
            // TEXID: 壁・床に貼るテクスチャの番号
            else if (values[0] == "TEXID" && values.size() >= 2)
            {
                textureIndex = std::atoi(values[1].c_str()); // テクスチャ番号の項目か判定
            }

            // POS: オブジェクトのワールド座標X/Y/Z
            else if (values[0] == "POS" && values.size() >= 4) // 配置位置の項目か判定
            {
                pos.x = static_cast<float>(std::atof(values[1].c_str())); 
                pos.y = static_cast<float>(std::atof(values[2].c_str())); 
                pos.z = static_cast<float>(std::atof(values[3].c_str()));
            }
            // ROT: オブジェクトの回転角X/Y/Z
            else if (values[0] == "ROT" && values.size() >= 4) // 配置回転の項目か判定
            {
                rot.x = static_cast<float>(std::atof(values[1].c_str())); 
                rot.y = static_cast<float>(std::atof(values[2].c_str())); 
                rot.z = static_cast<float>(std::atof(values[3].c_str()));
            }

            // 壁・床のサイズ項目
            else if ((isWall || isField) && values[0] == "SIZE" && values.size() >= 2) // 壁・床のSIZEだけ読み込む。球・キューブ配置側のSIZEは無視する
            {
                size3.x = static_cast<float>(std::atof(values[1].c_str()));

                // 2つ目のサイズ値があるか判定
                if (values.size() >= 3)
                {
                    size3.y = static_cast<float>(std::atof(values[2].c_str()));
                }

                // 3つ目のサイズ値があるか判定
                if (values.size() >= 4)
                {
                    size3.z = static_cast<float>(std::atof(values[3].c_str()));
                }

                size2 = D3DXVECTOR2(size3.x, size3.y); ballSize = size3.x;
            }
        }

        // 球・キューブはMODELNUMBERからモデル情報を引き、登録パスとモデル別サイズで生成する。
        if (isBall || isCube) // 条件を判定
        {
            if (modelIndex < 0 || modelIndex >= static_cast<int>(m_vModelInfo.size())) continue; // モデル番号が登録範囲外なら配置を中止
            ModelInfo& info = m_vModelInfo[modelIndex];

            if (isBall) // 球モデルとして配置するか判定
            {
                // 球モデル定義があれば、そのモデル番号のサイズを使う
                if (info.type == ModelInfo::MODEL_BALL)
                {
                    ballSize = info.size.x;
                }

                m_vpBall.push_back(CBallObject::Create(pos, rot, ballSize, info.path.c_str()));

                // 球オブジェクトの生成成功を確認
                if (m_vpBall.back())
                {
                    m_vpBall.back()->SetModelIdx(modelIndex); ++m_nCntModel;
                }
            }
            else
            {
                // キューブモデル定義があれば、そのモデル番号のサイズを使う
                if (info.type == ModelInfo::MODEL_CUBE)
                {
                    size2 = info.size;
                }

                m_vpCube.push_back(CCubeObject::Create(pos, rot, size2, info.path.c_str()));

                // キューブオブジェクトの生成成功を確認
                if (m_vpCube.back()) 
                {
                    m_vpCube.back()->SetModelIdx(modelIndex); ++m_nCntModel;
                }
            }
        }
        // 壁は位置・回転・サイズ・テクスチャ番号から生成する。
        else if (isWall) // 条件を判定
        {
            if (rot.y == 180.0f)
            {
                rot.y = D3DX_PI;          // Y回転180度をラジアンに変換
            }
            else if (rot.y == 90.0f)
            {
                rot.y = D3DX_PI * 0.5f;   // Y回転90度をラジアンに変換
            }
            else if (rot.y == -90.0f)
            {
                rot.y = D3DX_PI * -0.5f;  // Y回転-90度をラジアンに変換
            }

            m_vpWall.push_back(CWall::Create(pos, rot, size3, pTexture->GetAddress(textureIndex)));

            // 壁オブジェクトの生成成功を確認
            if (m_vpWall.back())
            {
                m_vpWall.back()->SetTexIdx(textureIndex);
            }
        }
        else
        {
            // 床は位置・サイズ・テクスチャ番号から生成する。
            m_vpField.push_back(CField::Create(pos, size3, pTexture->GetAddress(textureIndex), 200.0f));

            // 床オブジェクトの生成成功を確認
            if (m_vpField.back())
            {
                m_vpField.back()->SetTexIdx(textureIndex);
            }
        }
    }
}

//==================================================================================
// マップのモデル情報書き出し
//==================================================================================
void CProp::WriteSetData(void)
{
    std::ofstream writefile("data\\TEXT\\MapProp.txt");
    if (!writefile.is_open())
    {
        return;
    }

    writefile << "PROP_SCRIPT\n\n";
    writefile << "NUM_MODEL = " << m_nNumModel << "\n\n";
    writefile << "LOAD_MODELFILE\n\n";
    for (size_t i = 0; i < m_vModelFileNames.size(); ++i)
    {
        writefile << "MODEL_FILENAME = " << m_vModelFileNames[i] << "\t#[" << i << "]\n";
    }
    writefile << "\nEND_MODELFILE\n\nMODEL_SET\n";
    writefile << std::fixed << std::setprecision(3);

	//--- ボールオブジェクトの配置 ---//
    for (size_t i = 0; i < m_vpBall.size(); ++i)
    {
        const D3DXVECTOR3 pos = *m_vpBall[i]->GetPos();
        const D3DXVECTOR3 rot = *m_vpBall[i]->GetRot();
        writefile << "\tSET_BALLOBJECT\t#[" << i << "]\n"
                  << "\t\tMODELNUMBER = " << m_vpBall[i]->GetModelIdx() << "\n"
                  << "\t\tPOS = " << pos.x << " " << pos.y << " " << pos.z << "\n"
                  << "\t\tROT = " << rot.x << " " << rot.y << " " << rot.z << "\n"
                  << "\tEND_BALLOBJECT\n\n";
    }

	//--- キューブオブジェクトの配置 ---//
    for (size_t i = 0; i < m_vpCube.size(); ++i)
    {
        const D3DXVECTOR3 pos = *m_vpCube[i]->GetPos();
        const D3DXVECTOR3 rot = *m_vpCube[i]->GetRot();
        const D3DXVECTOR2 size = m_vpCube[i]->GetSize();
        writefile << "\tSET_BOXOBJECT\t#[" << i << "]\n"
                  << "\t\tMODELNUMBER = " << m_vpCube[i]->GetModelIdx() << "\n"
                  << "\t\tPOS = " << pos.x << " " << pos.y << " " << pos.z << "\n"
                  << "\t\tROT = " << rot.x << " " << rot.y << " " << rot.z << "\n"
                  << "\t\tSIZE = " << size.x << " " << size.y << "\n"
                  << "\tEND_BOXOBJECT\n\n";
    }

	//--- 壁の配置 ---//
    for (size_t i = 0; i < m_vpWall.size(); ++i)
    {
        const D3DXVECTOR3 pos = m_vpWall[i]->GetPosition();
        const D3DXVECTOR3 rot = m_vpWall[i]->GetRotation();
        const D3DXVECTOR3 size = m_vpWall[i]->GetSize();
        writefile << "\tSET_WALL\t#[" << i << "]\n"
                  << "\t\tPOS = " << pos.x << " " << pos.y << " " << pos.z << "\n"
                  << "\t\tROT = " << rot.x << " " << rot.y << " " << rot.z << "\n"
                  << "\t\tSIZE = " << size.x << " " << size.y << " " << size.z << "\n"
                  << "\t\tTEXID = " << m_vpWall[i]->GetTexIdx() << "\n"
                  << "\tEND_WALLSET\n\n";
    }

	//--- 床の配置 ---//
    for (size_t i = 0; i < m_vpField.size(); ++i)
    {
        const D3DXVECTOR3 pos = m_vpField[i]->GetPosition();
        const D3DXVECTOR3 size = m_vpField[i]->GetSize();
        writefile << "\tSET_FIELD\t#[" << i << "]\n"
                  << "\t\tPOS = " << pos.x << " " << pos.y << " " << pos.z << "\n"
                  << "\t\tSIZE = " << size.x << " " << size.y << " " << size.z << "\n"
                  << "\t\tTEXID = " << m_vpField[i]->GetTexIdx() << "\n"
                  << "\tEND_FIELDSET\n\n";
    }

    writefile << "END_MODELSET\n\nEND_SCRIPT\n";
}
