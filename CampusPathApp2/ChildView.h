// ChildView.h
#pragma once

// MFC 기본 헤더 (CWnd, CPoint, BOOL, CREATESTRUCT 등)
#include <afxwin.h>

// CImage 사용 (PNG 이미지)
#include <atlimage.h>

// STL 컨테이너
#include <vector>
#include <utility>

class CChildView : public CWnd
{
    // 생성자 / 소멸자
public:
    CChildView();
    virtual ~CChildView();

    // ====== 데이터들 ======
public:
    // 배경 캠퍼스 지도 이미지
    CImage m_bgImage;

    // 사용자가 찍은 점들
    std::vector<CPoint> m_points;

    // 검은 선(일반 경로) : 점 인덱스 쌍 (from, to)
    std::vector<std::pair<int, int>> m_edges;

    // 최단 경로(파란 선)에 포함된 점 인덱스들
    std::vector<int> m_shortestPath;

    // Shift로 선을 이을 때, 마지막으로 선택한 점 인덱스
    int m_lastEdgePoint;

    // Ctrl+Shift 로 최단 경로 계산할 때 시작 점 인덱스
    int m_pathStartPoint;

    // ====== 유틸 함수 ======
protected:
    // 클릭한 위치 근처에 있는 점 인덱스 반환 (없으면 -1)
    int  HitTestPoint(CPoint pt, int radius = 8);

    // 기존 간선(m_edges)을 이용해서 startIdx~endIdx 최단 경로 계산
    void ComputeShortestPath(int startIdx, int endIdx);

    // ====== MFC 기본 오버라이드 / 메시지 핸들러 ======
protected:
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs);

    afx_msg void OnPaint();                               // 화면 그리기
    afx_msg int  OnCreate(LPCREATESTRUCT lpCreateStruct); // 생성 시(이미지 로드)
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);// 마우스 왼쪽 버튼

    DECLARE_MESSAGE_MAP()
};
