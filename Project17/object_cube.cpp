//==================================================================================
//
//  箱判定をもつオブジェクト [object_cube.cpp]
//  Author : NAGATE
//
//==================================================================================

//**********************************************************************************
//	インクルードファイル
//**********************************************************************************
#include "main.h"
#include "object_cube.h"
#include "manager.h"
#include "game.h"
#include "objectX.h"
#include "player.h"
#include "score.h"
#include "util.h"
#include "prop.h"
#include "scene.h"

//**********************************************************************************
//	マクロ定義
//**********************************************************************************

//==================================================================================
// コンストラクタ
//==================================================================================
CCubeObject::CCubeObject()
{
	m_pos = NULL_D3DXVECTOR3;		// 位置
	m_rot = NULL_D3DXVECTOR3;		// 角度
	m_size = D3DXVECTOR2(0.0f, 0.0f);
}

//==================================================================================
// デストラクタ
//==================================================================================
CCubeObject::~CCubeObject()
{
}

//==================================================================================
// 生成( 生成モデルのファイル指定 )
//==================================================================================
CCubeObject* CCubeObject::Create(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 fSize,const char* pFileName)
{
	// インスタンス生成
	CCubeObject* pItem = new CCubeObject;

	// 初期化
	pItem->Init(pos, rot, fSize, pFileName);

	// ポインタをかえす
	return pItem;
}

//==================================================================================
// 初期化処理
//==================================================================================
HRESULT CCubeObject::Init(void)
{
	return S_FALSE;
}

//==================================================================================
// 初期化処理
//==================================================================================
HRESULT CCubeObject::Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 fSize, const char* pFileName)
{
	// Xモデルの初期化
	CObjectX::Init(pos, rot, pFileName);

	// 位置角度の保存
	m_pos = pos;
	m_rot = rot;
	m_size = fSize;

	return S_OK;
}

//==================================================================================
// 終了処理
//==================================================================================
void CCubeObject::Uninit(void)
{
	CObjectX::Uninit();
}
//==================================================================================
// 更新処理
//==================================================================================
void CCubeObject::Update(void)
{
	// プレイヤーを取得
	CManager* pManager = CManager::GetManager();
	CScene* pScene = pManager->GetScene();
	CPlayer* pPlayer = pScene->GetPlayer();

	// 当たり判定
	CubeCollision(pPlayer->GetPPos(), pPlayer->GetPosDest(), pPlayer->GetRadius(), pPlayer->GetRadius());
}

//==================================================================================
// 描画処理呼び出し
//==================================================================================
void CCubeObject::Draw(void)
{
	CObjectX::Draw();
}

//==================================================================================
// 当たり判定(箱)
//==================================================================================
bool CCubeObject::CubeCollision(D3DXVECTOR3* pos, D3DXVECTOR3 posold, float fRange, float fRadius)
{
	// 箱の各辺
	float left = m_pos.x - m_size.x;
	float right = m_pos.x + m_size.x;
	float front = m_pos.z - m_size.y;
	float back = m_pos.z + m_size.y;
	
	// プレイヤーに最も近い箱の座標を求める
	float closestX = pos->x;
	float closestZ = pos->z;
	
	if (closestX < left)  closestX = left;
	if (closestX > right) closestX = right;
	
	if (closestZ < front) closestZ = front;
	if (closestZ > back)  closestZ = back;
	
	// プレイヤーから最近接点へのベクトル
	float dx = pos->x - closestX;
	float dz = pos->z - closestZ;
	
	// 距離の2乗
	float distSq = dx * dx + dz * dz;
	
	// 接触していない
	if (distSq > fRange * fRange)
	{
	    return false;
	}
	
	//================================
	// 箱の外側にいる場合
	//================================
	if (distSq > 0.0001f)
	{
		float dist = sqrtf(distSq);
	
		// 押し戻す方向（正規化）
		float normalX = dx / dist;
		float normalZ = dz / dist;
	
		// めり込んでいる距離
		float penetration = fRange - dist;
	
		// 押し戻す
		pos->x += normalX * penetration;
		pos->z += normalZ * penetration;
	}
	//================================
	// 箱の内側にいる場合
	//================================
	else
	{
	    // 各辺までの距離
	    float dLeft = pos->x - left;
	    float dRight = right - pos->x;
	    float dFront = pos->z - front;
	    float dBack = back - pos->z;
	
	    // 最も近い面から押し出す
	    float minDist = dLeft;
	
	    int nDir = 0;
	
	    if (dRight < minDist)
	    {
	        minDist = dRight;
	        nDir = 1;
	    }
	
	    if (dFront < minDist)
	    {
	        minDist = dFront;
	        nDir = 2;
	    }
	
	    if (dBack < minDist)
	    {
	        minDist = dBack;
	        nDir = 3;
	    }
	
	    switch (nDir)
	    {
	    case 0:
	        pos->x = left - fRange;
	        break;
	
	    case 1:
	        pos->x = right + fRange;
	        break;
	
	    case 2:
	        pos->z = front - fRange;
	        break;
	
	    case 3:
	        pos->z = back + fRange;
	        break;
	    }
	}

	return true;
#if 0

	bool bInside = false;		// 内側にいるか

	// 箱の内外判定
	if (pos->x + fRange >= m_pos.x - m_size.x && pos->x - fRange <= m_pos.x + m_size.x &&
		pos->z + fRange >= m_pos.z - m_size.y && pos->z - fRange <= m_pos.z + m_size.y)
	{// 内側にいる
		bInside = true;
	}

	// 押し返す向きの判定
	if (bInside == true)
	{
		if (posold.x - fRange >= m_pos.x + m_size.x)		// 右
		{
			//pos->x = posold.x;
			pos->x = m_pos.x + m_size.x + fRange;
		}

		if (posold.x + fRange <= m_pos.x - m_size.x)	// 左
		{
			//pos->x = posold.x;
			pos->x = m_pos.x - m_size.x - fRange;
		}

		if (posold.z - fRange >= m_pos.z + m_size.y)	// 奥
		{
			//pos->z = posold.z;
			pos->z = m_pos.z + m_size.y + fRange;
		}
		
		if (posold.z + fRange <= m_pos.z - m_size.y)	// 手前
		{
			//pos->z = posold.z;
			pos->z = m_pos.z - m_size.y - fRange;
		}

		return true;
	}

	// 接触しなかった
	return false;
#endif
}