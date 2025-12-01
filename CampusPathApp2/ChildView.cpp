// ChildView.cpp

#include "pch.h"
#include "framework.h"
#include "CampusPathApp2.h"   // ★ 여기 YOURPROJECTNAME 을 네 프로젝트 이름으로 바꾸기
#include "ChildView.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

#include <queue>
#include <cmath>
#include <algorithm>    // std::reverse

// ======================= 생성자 / 소멸자 ===========================

CChildView::CChildView()
    : m_lastEdgePoint(-1)
    , m_pathStartPoint(-1)
{
}

CChildView::~CChildView()
{
}

// ======================= 메시지 맵 ===============================

BEGIN_MESSAGE_MAP(CChildView, CWnd)
    ON_WM_PAINT()
    ON_WM_CREATE()
    ON_WM_LBUTTONDOWN()
END_MESSAGE_MAP()

// ======================= PreCreateWindow =========================

BOOL CChildView::PreCreateWindow(CREATESTRUCT& cs)
{
    if (!CWnd::PreCreateWindow(cs))
        return FALSE;

    cs.dwExStyle |= WS_EX_CLIENTEDGE;
    cs.lpszClass = AfxRegisterWndClass(
        CS_HREDRAW | CS_VREDRAW,
        ::LoadCursor(nullptr, IDC_ARROW),
        (HBRUSH)(COLOR_WINDOW + 1), nullptr);

    return TRUE;
}

// ======================= OnCreate : 이미지 로드 ===================

int CChildView::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;

    // 실행 파일이 있는 폴더(예: Debug)에 campus_map.png 있다고 가정
    HRESULT hr = m_bgImage.Load(_T("C:\\Users\\asaas\\source\\repos\\CampusPathApp2\\x64\\Debug\\campus_map.png"));
    if (FAILED(hr))
    {
        AfxMessageBox(_T("campus_map.png 로드 실패"));
    }
    return 0;
}

// ======================= OnPaint : 화면 그리기 ====================

void CChildView::OnPaint()
{
    CPaintDC dc(this);

    CRect rc;
    GetClientRect(&rc);

    // 배경 이미지
    if (!m_bgImage.IsNull())
    {
        m_bgImage.StretchBlt(dc.m_hDC,
            0, 0, rc.Width(), rc.Height(),
            0, 0, m_bgImage.GetWidth(), m_bgImage.GetHeight(),
            SRCCOPY);
    }

    CPen penBlack(PS_SOLID, 2, RGB(0, 0, 0));
    CPen penBlue(PS_SOLID, 2, RGB(0, 0, 255));
    CPen* pOldPen = dc.SelectObject(&penBlack);

    // 검은 선 (일반 경로)
    for (auto& e : m_edges)
    {
        int a = e.first;
        int b = e.second;
        if (a < 0 || a >= (int)m_points.size()) continue;
        if (b < 0 || b >= (int)m_points.size()) continue;

        dc.MoveTo(m_points[a]);
        dc.LineTo(m_points[b]);
    }

    // 파란 선 (최단 경로)
    if (m_shortestPath.size() >= 2)
    {
        dc.SelectObject(&penBlue);
        for (size_t i = 1; i < m_shortestPath.size(); ++i)
        {
            int a = m_shortestPath[i - 1];
            int b = m_shortestPath[i];
            if (a < 0 || a >= (int)m_points.size()) continue;
            if (b < 0 || b >= (int)m_points.size()) continue;

            dc.MoveTo(m_points[a]);
            dc.LineTo(m_points[b]);
        }
        dc.SelectObject(&penBlack);
    }

    // 점(검은색 원)
    CBrush brushBlack(RGB(0, 0, 0));
    CBrush* pOldBrush = dc.SelectObject(&brushBlack);

    const int r = 4;
    for (auto& p : m_points)
    {
        dc.Ellipse(p.x - r, p.y - r, p.x + r, p.y + r);
    }

    dc.SelectObject(pOldBrush);
    dc.SelectObject(pOldPen);
}

// ======================= 마우스 클릭 처리 =========================

void CChildView::OnLButtonDown(UINT nFlags, CPoint point)
{
    bool bCtrl = (nFlags & MK_CONTROL) != 0;
    bool bShift = (nFlags & MK_SHIFT) != 0;

    int hitIndex = HitTestPoint(point); // 기존 점 클릭했는지

    // Ctrl + Shift : 최단 경로 계산
    if (bCtrl && bShift)
    {
        if (hitIndex != -1)
        {
            if (m_pathStartPoint == -1)
            {
                m_pathStartPoint = hitIndex;   // 시작점 지정
                m_shortestPath.clear();
            }
            else if (m_pathStartPoint != hitIndex)
            {
                // 도착점 지정 → 최단 경로 계산
                ComputeShortestPath(m_pathStartPoint, hitIndex);
                m_pathStartPoint = -1;
            }
        }
    }
    // Ctrl 만 눌림 : 새 점 생성
    else if (bCtrl && !bShift)
    {
        if (hitIndex == -1)
        {
            m_points.push_back(point);
            m_shortestPath.clear();
            Invalidate();
        }
    }
    // Shift 만 눌림 : 점 잇기(검은 선)
    else if (!bCtrl && bShift)
    {
        if (hitIndex != -1)
        {
            if (m_lastEdgePoint != -1 && m_lastEdgePoint != hitIndex)
            {
                m_edges.push_back(std::make_pair(m_lastEdgePoint, hitIndex));
            }
            m_lastEdgePoint = hitIndex;
            m_shortestPath.clear();
            Invalidate();
        }
    }
    // 아무 키 없이 클릭 : 선택 초기화
    else
    {
        m_lastEdgePoint = -1;
        m_pathStartPoint = -1;
        m_shortestPath.clear();
        Invalidate();
    }

    CWnd::OnLButtonDown(nFlags, point);
}

// ======================= 점 히트 테스트 ==========================

int CChildView::HitTestPoint(CPoint pt, int radius)
{
    int r2 = radius * radius;
    for (int i = 0; i < (int)m_points.size(); ++i)
    {
        int dx = m_points[i].x - pt.x;
        int dy = m_points[i].y - pt.y;
        if (dx * dx + dy * dy <= r2)
            return i;
    }
    return -1;
}

// ======================= 최단 경로 계산 (다익스트라) =============

void CChildView::ComputeShortestPath(int startIdx, int endIdx)
{
    int n = (int)m_points.size();
    if (startIdx < 0 || startIdx >= n) return;
    if (endIdx < 0 || endIdx >= n) return;

    // 간선 리스트 → 인접 리스트
    std::vector<std::vector<int>> adj(n);
    for (auto& e : m_edges)
    {
        int a = e.first;
        int b = e.second;
        if (a < 0 || a >= n) continue;
        if (b < 0 || b >= n) continue;
        adj[a].push_back(b);
        adj[b].push_back(a);   // 무방향 그래프
    }

    const double INF = 1e18;
    std::vector<double> dist(n, INF);
    std::vector<int>    prev(n, -1);

    struct Node {
        double d;
        int    v;
        bool operator>(const Node& o) const { return d > o.d; }
    };

    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> pq;

    dist[startIdx] = 0.0;
    pq.push({ 0.0, startIdx });

    auto GetWeight = [&](int a, int b) -> double
        {
            double dx = (double)m_points[a].x - m_points[b].x;
            double dy = (double)m_points[a].y - m_points[b].y;
            return std::sqrt(dx * dx + dy * dy);   // 두 점 사이 거리
        };

    while (!pq.empty())
    {
        Node cur = pq.top();
        pq.pop();
        if (cur.d > dist[cur.v]) continue;
        if (cur.v == endIdx)    break;

        for (int to : adj[cur.v])
        {
            double w = GetWeight(cur.v, to);
            if (dist[cur.v] + w < dist[to])
            {
                dist[to] = dist[cur.v] + w;
                prev[to] = cur.v;
                pq.push({ dist[to], to });
            }
        }
    }

    m_shortestPath.clear();

    if (dist[endIdx] >= INF / 2)
    {
        AfxMessageBox(_T("두 점을 잇는 경로가 없습니다."));
        Invalidate();
        return;
    }

    // prev[]를 거꾸로 따라가서 경로 재구성
    for (int v = endIdx; v != -1; v = prev[v])
        m_shortestPath.push_back(v);

    std::reverse(m_shortestPath.begin(), m_shortestPath.end());
    Invalidate();
}
