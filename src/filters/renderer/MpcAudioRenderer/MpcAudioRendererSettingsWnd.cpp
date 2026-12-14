/*
 * (C) 2010-2026 see Authors.txt
 *
 * This file is part of MPC-BE.
 *
 * MPC-BE is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * MPC-BE is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "stdafx.h"
#include <mmdeviceapi.h>
#include <FunctionDiscoveryKeys_devpkey.h>
#include <ks.h>
#include <ksmedia.h>
#include "MpcAudioRendererSettingsWnd.h"
#include "DSUtil/DSUtil.h"
#include "DSUtil/AudioParser.h"

// The target loudness is stored in tenths of LKFS; the edit box shows LKFS.
static CString FormatLkfs10(int v)
{
	CString s;
	s.Format(L"%.1f", v / 10.0);
	return s;
}

static int ParseLkfs10(const CWnd& ed)
{
	CString s;
	ed.GetWindowText(s);
	s.Replace(L',', L'.');
	double d = _wtof(s);
	d = d < -40.0 ? -40.0 : (d > -10.0 ? -10.0 : d);
	return (int)(d >= 0.0 ? d * 10.0 + 0.5 : d * 10.0 - 0.5);
}

//
// CMpcAudioRendererSettingsWnd
//

CMpcAudioRendererSettingsWnd::CMpcAudioRendererSettingsWnd()
{
}

bool CMpcAudioRendererSettingsWnd::OnConnect(const std::list<CComQIPtr<IUnknown, &IID_IUnknown>>& pUnks)
{
	ASSERT(!m_pMAR);

	m_pMAR.Release();

	for (auto& pUnk : pUnks) {
		m_pMAR = pUnk;
		if (m_pMAR) {
			return true;
		}
	}

	return false;
}

void CMpcAudioRendererSettingsWnd::OnDisconnect()
{
	m_pMAR.Release();
}

bool CMpcAudioRendererSettingsWnd::OnActivate()
{
	const DWORD dwStyle = WS_VISIBLE | WS_CHILD | WS_TABSTOP;
	const int h20 = ScaleY(20);
	const int h25 = ScaleY(25);
	const int h35 = ScaleY(35);
	CPoint p(10, 10);

	m_txtSoundDevice.Create(ResStr(IDS_ARS_SOUND_DEVICE), WS_VISIBLE | WS_CHILD, CRect(p, CSize(ScaleX(320), m_fontheight)), this, (UINT)IDC_STATIC);
	p.y += h20;
	m_cbSoundDevice.Create(dwStyle | CBS_DROPDOWNLIST | WS_VSCROLL, CRect(p, CSize(ScaleX(320), 200)), this, IDC_PP_SOUND_DEVICE);
	p.y += h35;

	m_txtWasapiMode.Create(ResStr(IDS_ARS_WASAPI_MODE), WS_VISIBLE | WS_CHILD, CRect(p, CSize(ScaleX(200), m_fontheight)), this, (UINT)IDC_STATIC);
	m_cbWasapiMode.Create(dwStyle | CBS_DROPDOWNLIST | WS_VSCROLL, CRect(p + CPoint(ScaleX(200), -4), CSize(ScaleX(120), 200)), this, IDC_PP_WASAPI_MODE);
	m_cbWasapiMode.AddString(ResStr(IDS_ARS_SHARED));
	m_cbWasapiMode.AddString(ResStr(IDS_ARS_EXCLUSIVE));
	p.y += h25;
	m_txtWasapiMethod.Create(ResStr(IDS_ARS_WASAPI_METHOD), WS_VISIBLE | WS_CHILD, CRect(p, CSize(ScaleX(200), m_fontheight)), this, (UINT)IDC_STATIC);
	m_cbWasapiMethod.Create(dwStyle | CBS_DROPDOWNLIST | WS_VSCROLL, CRect(p + CPoint(ScaleX(200), -4), CSize(ScaleX(120), 200)), this, IDC_PP_WASAPI_METHOD);
	m_cbWasapiMethod.AddString(L"Event");
	m_cbWasapiMethod.AddString(L"Push");
	p.y += h25;
	m_txtDevicePeriod.Create(ResStr(IDS_ARS_DEVICE_PERIOD), WS_VISIBLE | WS_CHILD, CRect(p, CSize(ScaleX(200), m_fontheight)), this, (UINT)IDC_STATIC);
	m_cbDevicePeriod.Create(dwStyle | CBS_DROPDOWNLIST | WS_VSCROLL, CRect(p + CPoint(ScaleX(200), -4), CSize(ScaleX(120), 200)), this, IDC_PP_WASAPI_DEVICE_PERIOD);
	AddStringData(m_cbDevicePeriod, ResStr(IDS_AG_DEFAULT), 0);
	AddStringData(m_cbDevicePeriod, L"50 ms", 50);
	AddStringData(m_cbDevicePeriod, L"100 ms", 100);
	p.y += h25;
	m_cbUseBitExactOutput.Create(ResStr(IDS_ARS_BITEXACT_OUTPUT), dwStyle | BS_AUTOCHECKBOX | BS_LEFTTEXT, CRect(p, CSize(ScaleX(320), m_fontheight)), this, IDC_PP_USE_BITEXACT_OUTPUT);
	p.y += h20;
	m_cbUseSystemLayoutChannels.Create(ResStr(IDS_ARS_SYSTEM_LAYOUT_CHANNELS), dwStyle | BS_AUTOCHECKBOX | BS_LEFTTEXT, CRect(p, CSize(ScaleX(320), m_fontheight)), this, IDC_PP_USE_SYSTEM_LAYOUT_CHANNELS);
	p.y += h20;
	m_cbAltCheckFormat.Create(ResStr(IDS_ARS_ALT_CHECK_FORMAT), dwStyle | BS_AUTOCHECKBOX | BS_LEFTTEXT, CRect(p, CSize(ScaleX(320), m_fontheight)), this, IDC_PP_ALT_FORMAT_CHECK);
	p.y += h20;
	m_cbReleaseDeviceIdle.Create(ResStr(IDS_ARS_RELEASE_DEVICE_IDLE), dwStyle | BS_AUTOCHECKBOX | BS_LEFTTEXT, CRect(p, CSize(ScaleX(320), m_fontheight)), this, IDC_PP_FREE_DEVICE_INACTIVE);
	p.y += h20;
	m_cbUseCrossFeed.Create(ResStr(IDS_ARS_CROSSFEED), dwStyle | BS_AUTOCHECKBOX | BS_LEFTTEXT, CRect(p, CSize(ScaleX(320), m_fontheight)), this, IDC_PP_USE_CROSSFEED);
	p.y += h20;
	m_cbDummyChannels.Create(ResStr(IDS_ARS_DUMMY_CHANNELS), dwStyle | BS_AUTOCHECKBOX | BS_LEFTTEXT, CRect(p, CSize(ScaleX(320), m_fontheight)), this, IDC_PP_DUMMY_CHANNELS);
	p.y += h20;
	m_cbPauseKeepActive.Create(ResStr(IDS_ARS_PAUSE_KEEP_ACTIVE), dwStyle | BS_AUTOCHECKBOX | BS_LEFTTEXT, CRect(p, CSize(ScaleX(320), m_fontheight)), this, IDC_PP_PAUSE_KEEP_ACTIVE);
	p.y += h20;
	m_cbAtmosObjects.Create(L"TrueHD: decode and output as Atmos objects\n(Windows Spatial Sound)", dwStyle | BS_AUTOCHECKBOX | BS_LEFTTEXT | BS_MULTILINE, CRect(p, CSize(ScaleX(320), m_fontheight * 2 + 2)), this, IDC_PP_ATMOS_OBJECTS);
	p.y += h20 + m_fontheight;
	m_cbEac3Objects.Create(L"E-AC-3 (DD+, DD+ Atmos): decode and output as objects\n(Windows Spatial Sound)", dwStyle | BS_AUTOCHECKBOX | BS_LEFTTEXT | BS_MULTILINE, CRect(p, CSize(ScaleX(320), m_fontheight * 2 + 2)), this, IDC_PP_EAC3_OBJECTS);
	p.y += h20 + m_fontheight;
	m_cbHeightObjects.Create(L"DTS:X / PCM with height channels: output as objects\n(Windows Spatial Sound)", dwStyle | BS_AUTOCHECKBOX | BS_LEFTTEXT | BS_MULTILINE, CRect(p, CSize(ScaleX(320), m_fontheight * 2 + 2)), this, IDC_PP_HEIGHT_OBJECTS);
	p.y += h20 + m_fontheight;
	m_txtDialnorm.Create(L"E-AC-3 Atmos dialnorm:", WS_VISIBLE | WS_CHILD, CRect(p, CSize(ScaleX(180), m_fontheight)), this, (UINT)IDC_STATIC);
	m_cbDialnorm.Create(dwStyle | CBS_DROPDOWNLIST | WS_VSCROLL, CRect(CPoint(p.x + ScaleX(190), p.y - 3), CSize(ScaleX(130), m_fontheight * 8)), this, IDC_PP_DIALNORM);
	m_cbDialnorm.AddString(L"Follow the stream");
	m_cbDialnorm.AddString(L"Ignore");
	p.y += h25;
	m_txtDrc.Create(L"E-AC-3 Atmos dynamic range (DRC):", WS_VISIBLE | WS_CHILD, CRect(p, CSize(ScaleX(180), m_fontheight)), this, (UINT)IDC_STATIC);
	m_cbDrc.Create(dwStyle | CBS_DROPDOWNLIST | WS_VSCROLL, CRect(CPoint(p.x + ScaleX(190), p.y - 3), CSize(ScaleX(130), m_fontheight * 8)), this, IDC_PP_DRC);
	m_cbDrc.AddString(L"Off");
	m_cbDrc.AddString(L"Line");
	m_cbDrc.AddString(L"RF");
	p.y += h25;
	m_txtTarget.Create(L"Target loudness, LKFS (-31 = no change):", WS_VISIBLE | WS_CHILD, CRect(p, CSize(ScaleX(230), m_fontheight)), this, (UINT)IDC_STATIC);
	m_edTarget.Create(dwStyle | WS_BORDER | ES_AUTOHSCROLL | ES_RIGHT, CRect(CPoint(p.x + ScaleX(240), p.y - 2), CSize(ScaleX(70), m_fontheight + 6)), this, IDC_PP_TARGET);
	p.y += h25;
	m_cbVideoSync.Create(L"Sync audio to display refresh (ReClock-style, resamples)", dwStyle | BS_AUTOCHECKBOX | BS_LEFTTEXT, CRect(p, CSize(ScaleX(320), m_fontheight)), this, IDC_PP_VIDEO_SYNC);
	p.y += h20;
	m_cbDiagnosticLog.Create(L"Write diagnostic log (SpatialClock.log, next to the .ax)", dwStyle | BS_AUTOCHECKBOX | BS_LEFTTEXT, CRect(p, CSize(ScaleX(320), m_fontheight)), this, IDC_PP_DIAGNOSTIC_LOG);
	p.y += h20;
	p.x += ScaleX(240);
	m_btnReset.Create(ResStr(IDS_FILTER_RESET_SETTINGS), dwStyle | BS_MULTILINE, CRect(p, CSize(ScaleX(80), ScaleX(32))), this, IDC_PP_RESET);

	// The page scrolls when its window is smaller than the controls (the host decides the window size).
	m_nContentHeight = p.y + ScaleX(32) + 10;
	m_nScrollPos = 0;
	ModifyStyle(0, WS_VSCROLL, SWP_FRAMECHANGED);
	UpdateScroll();

	AudioDevices::GetActiveAudioDevices(nullptr, &m_deviceList, nullptr, TRUE);
	for (const auto& device : m_deviceList) {
		m_cbSoundDevice.AddString(device.deviceName);
	}

	if (m_pMAR) {
		if (m_cbSoundDevice.GetCount() > 0) {
			int idx = 0;
			bool bFound = false;
			CString deviceId, deviceName;
			m_pMAR->GetDeviceId(deviceId, deviceName);
			for (size_t i = 0; i < m_deviceList.size(); i++) {
				if (m_deviceList[i].deviceId == deviceId) {
					idx = i;
					bFound = true;
					break;
				}
			}

			if (!bFound && !deviceId.IsEmpty() && !deviceName.IsEmpty()) {
				for (size_t i = 0; i < m_deviceList.size(); i++) {
					if (m_deviceList[i].deviceName == deviceName) {
						idx = i;
						break;
					}
				}
			}

			m_cbSoundDevice.SetCurSel(idx);
		}
		m_cbWasapiMode.SetCurSel(m_pMAR->GetWasapiMode());
		m_cbWasapiMethod.SetCurSel(m_pMAR->GetWasapiMethod());
		SelectByItemData(m_cbDevicePeriod, m_pMAR->GetDevicePeriod());
		m_cbUseBitExactOutput.SetCheck(m_pMAR->GetBitExactOutput());
		m_cbUseSystemLayoutChannels.SetCheck(m_pMAR->GetSystemLayoutChannels());
		m_cbAltCheckFormat.SetCheck(m_pMAR->GetAltCheckFormat());
		m_cbReleaseDeviceIdle.SetCheck(m_pMAR->GetReleaseDeviceIdle());
		m_cbUseCrossFeed.SetCheck(m_pMAR->GetCrossFeed());
		m_cbDummyChannels.SetCheck(m_pMAR->GetDummyChannels());
		m_cbPauseKeepActive.SetCheck(m_pMAR->GetPauseKeepActive());
		m_cbAtmosObjects.SetCheck(m_pMAR->GetAtmosObjects());
		m_cbVideoSync.SetCheck(m_pMAR->GetVideoSync());
		m_cbHeightObjects.SetCheck(m_pMAR->GetHeightObjects());
		m_cbEac3Objects.SetCheck(m_pMAR->GetEac3Objects());
		m_cbDiagnosticLog.SetCheck(m_pMAR->GetDiagnosticLog());
		m_cbDialnorm.SetCurSel(m_pMAR->GetDialnormMode());
		m_cbDrc.SetCurSel(m_pMAR->GetDrcMode());
		m_edTarget.SetWindowText(FormatLkfs10(m_pMAR->GetTargetLkfs10()));
		OnSelChangeDialnorm();
	}

	for (CWnd* pWnd = GetWindow(GW_CHILD); pWnd; pWnd = pWnd->GetNextWindow()) {
		pWnd->SetFont(&m_font, FALSE);
	}

	CorrectComboListWidth(m_cbSoundDevice);

	SetCursor(m_hWnd, IDC_ARROW);
	SetCursor(m_hWnd, IDC_PP_SOUND_DEVICE, IDC_HAND);

	OnClickedWasapiMode();

	OnClickedFreeDeviceInactive();
	OnClickedPauseWhiteNoice();

	EnableToolTips(TRUE);

	return true;
}

void CMpcAudioRendererSettingsWnd::OnDeactivate()
{
}

bool CMpcAudioRendererSettingsWnd::OnApply()
{
	OnDeactivate();

	if (m_pMAR) {
		m_pMAR->SetWasapiMode(m_cbWasapiMode.GetCurSel());
		m_pMAR->SetWasapiMethod(m_cbWasapiMethod.GetCurSel());
		m_pMAR->SetDevicePeriod(GetCurItemData(m_cbDevicePeriod));
		m_pMAR->SetBitExactOutput(m_cbUseBitExactOutput.GetCheck());
		m_pMAR->SetSystemLayoutChannels(m_cbUseSystemLayoutChannels.GetCheck());
		m_pMAR->SetAltCheckFormat(m_cbAltCheckFormat.GetCheck());
		m_pMAR->SetReleaseDeviceIdle(m_cbReleaseDeviceIdle.GetCheck());
		m_pMAR->SetCrossFeed(m_cbUseCrossFeed.GetCheck());
		m_pMAR->SetDummyChannels(m_cbDummyChannels.GetCheck());
		m_pMAR->SetPauseKeepActive(m_cbPauseKeepActive.GetCheck());
		m_pMAR->SetAtmosObjects(m_cbAtmosObjects.GetCheck());
		m_pMAR->SetVideoSync(m_cbVideoSync.GetCheck());
		m_pMAR->SetHeightObjects(m_cbHeightObjects.GetCheck());
		m_pMAR->SetEac3Objects(m_cbEac3Objects.GetCheck());
		m_pMAR->SetDiagnosticLog(m_cbDiagnosticLog.GetCheck());
		m_pMAR->SetDialnormMode(m_cbDialnorm.GetCurSel() > 0 ? 1 : 0);
		m_pMAR->SetDrcMode(m_cbDrc.GetCurSel() < 0 ? 1 : m_cbDrc.GetCurSel());
		m_pMAR->SetTargetLkfs10(ParseLkfs10(m_edTarget));
		int idx = m_cbSoundDevice.GetCurSel();
		if (idx >= 0) {
			m_pMAR->SetDeviceId(m_deviceList[idx].deviceId, m_deviceList[idx].deviceName);
		}
		m_pMAR->Apply();
	}

	return true;
}

BEGIN_MESSAGE_MAP(CMpcAudioRendererSettingsWnd, CInternalPropertyPageWnd)
	ON_CBN_SELCHANGE(IDC_PP_WASAPI_MODE, OnClickedWasapiMode)
	ON_BN_CLICKED(IDC_PP_USE_BITEXACT_OUTPUT, OnClickedBitExact)
	ON_BN_CLICKED(IDC_PP_FREE_DEVICE_INACTIVE, OnClickedFreeDeviceInactive)
	ON_BN_CLICKED(IDC_PP_PAUSE_KEEP_ACTIVE, OnClickedPauseWhiteNoice)
	ON_BN_CLICKED(IDC_PP_RESET, OnBnClickedReset)
	ON_CBN_SELCHANGE(IDC_PP_DIALNORM, OnSelChangeDialnorm)
	ON_WM_VSCROLL()
	ON_WM_MOUSEWHEEL()
	ON_WM_SIZE()
	ON_NOTIFY_EX(TTN_NEEDTEXTW, 0, OnToolTipNotify)
END_MESSAGE_MAP()


void CMpcAudioRendererSettingsWnd::OnClickedWasapiMode()
{
	int selected = m_cbWasapiMode.GetCurSel();
	m_cbUseBitExactOutput.EnableWindow(selected == (int)MODE_WASAPI_EXCLUSIVE);
	OnClickedBitExact();
}

void CMpcAudioRendererSettingsWnd::OnClickedBitExact()
{
	m_cbUseSystemLayoutChannels.EnableWindow(m_cbUseBitExactOutput.GetCheck() && m_cbUseBitExactOutput.IsWindowEnabled());
	m_cbAltCheckFormat.EnableWindow(m_cbUseBitExactOutput.GetCheck() && m_cbUseBitExactOutput.IsWindowEnabled());
}

void CMpcAudioRendererSettingsWnd::OnClickedFreeDeviceInactive()
{
	m_cbPauseKeepActive.EnableWindow(!m_cbReleaseDeviceIdle.GetCheck());
}

void CMpcAudioRendererSettingsWnd::OnClickedPauseWhiteNoice()
{
	m_cbReleaseDeviceIdle.EnableWindow(!m_cbPauseKeepActive.GetCheck());
}

void CMpcAudioRendererSettingsWnd::UpdateScroll()
{
	if (!m_hWnd || m_nContentHeight <= 0) {
		return;
	}
	CRect rc;
	GetClientRect(&rc);
	const int maxPos = std::max(0, m_nContentHeight - rc.Height());
	if (m_nScrollPos > maxPos) {
		ScrollTo(maxPos);
	}
	SCROLLINFO si = { sizeof(si) };
	si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
	si.nMin  = 0;
	si.nMax  = m_nContentHeight - 1;
	si.nPage = rc.Height();
	si.nPos  = m_nScrollPos;
	SetScrollInfo(SB_VERT, &si, TRUE);
}

void CMpcAudioRendererSettingsWnd::ScrollTo(int pos)
{
	CRect rc;
	GetClientRect(&rc);
	pos = std::min(std::max(pos, 0), std::max(0, m_nContentHeight - rc.Height()));
	if (pos == m_nScrollPos) {
		return;
	}
	ScrollWindow(0, m_nScrollPos - pos); // moves the child windows
	m_nScrollPos = pos;
	SetScrollPos(SB_VERT, pos, TRUE);
}

void CMpcAudioRendererSettingsWnd::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	CRect rc;
	GetClientRect(&rc);
	const int line = 20;
	int pos = m_nScrollPos;
	switch (nSBCode) {
		case SB_LINEUP:        pos -= line; break;
		case SB_LINEDOWN:      pos += line; break;
		case SB_PAGEUP:        pos -= rc.Height(); break;
		case SB_PAGEDOWN:      pos += rc.Height(); break;
		case SB_TOP:           pos = 0; break;
		case SB_BOTTOM:        pos = m_nContentHeight; break;
		case SB_THUMBTRACK:
		case SB_THUMBPOSITION: {
			SCROLLINFO si = { sizeof(si) };
			si.fMask = SIF_TRACKPOS;
			GetScrollInfo(SB_VERT, &si);
			pos = si.nTrackPos;
			break;
		}
		default: return;
	}
	ScrollTo(pos);
}

BOOL CMpcAudioRendererSettingsWnd::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	ScrollTo(m_nScrollPos - zDelta / WHEEL_DELTA * 60);
	return TRUE;
}

void CMpcAudioRendererSettingsWnd::OnSize(UINT nType, int cx, int cy)
{
	CInternalPropertyPageWnd::OnSize(nType, cx, cy);
	UpdateScroll();
}

void CMpcAudioRendererSettingsWnd::OnSelChangeDialnorm()
{
	// The target loudness works on top of the dialnorm normalization, so it needs "Follow the stream".
	m_edTarget.EnableWindow(m_cbDialnorm.GetCurSel() <= 0);
}

void CMpcAudioRendererSettingsWnd::OnBnClickedReset()
{
	m_cbWasapiMode.SetCurSel(MODE_WASAPI_SHARED);
	m_cbWasapiMethod.SetCurSel(WASAPI_METHOD::EVENT);
	SelectByItemData(m_cbDevicePeriod, 50);

	m_cbUseBitExactOutput.SetCheck(BST_CHECKED);
	m_cbUseSystemLayoutChannels.SetCheck(BST_CHECKED);
	m_cbAltCheckFormat.SetCheck(BST_UNCHECKED);
	m_cbReleaseDeviceIdle.SetCheck(BST_CHECKED);
	m_cbUseCrossFeed.SetCheck(BST_UNCHECKED);
	m_cbDummyChannels.SetCheck(BST_UNCHECKED);
	m_cbPauseKeepActive.SetCheck(BST_UNCHECKED);
	m_cbAtmosObjects.SetCheck(BST_CHECKED);
	m_cbVideoSync.SetCheck(BST_CHECKED);
	m_cbHeightObjects.SetCheck(BST_CHECKED);
	m_cbEac3Objects.SetCheck(BST_CHECKED);
	m_cbDiagnosticLog.SetCheck(BST_UNCHECKED);
	m_cbDialnorm.SetCurSel(0);
	m_cbDrc.SetCurSel(1);
	m_edTarget.SetWindowText(L"-31.0");
	OnSelChangeDialnorm();

	OnClickedWasapiMode();

	OnClickedFreeDeviceInactive();
	OnClickedPauseWhiteNoice();
}

BOOL CMpcAudioRendererSettingsWnd::OnToolTipNotify(UINT id, NMHDR * pNMHDR, LRESULT * pResult)
{
	TOOLTIPTEXTW* pTTT = (TOOLTIPTEXTW*)pNMHDR;

	if (pNMHDR->code == TTN_NEEDTEXTW && (pTTT->uFlags & TTF_IDISHWND)) {
		static CString strTipText;
		UINT_PTR nID = pNMHDR->idFrom;

		CToolTipCtrl* pToolTip = AfxGetModuleThreadState()->m_pToolTip;
		if (pToolTip) {
			pToolTip->SetMaxTipWidth(SHRT_MAX);
		}

		nID = ::GetDlgCtrlID((HWND)nID);
		switch (nID) {
		case IDC_PP_USE_BITEXACT_OUTPUT:
			strTipText = ResStr(IDS_ARS_TIP_BITEXACT_OUTPUT);
			break;
		case IDC_PP_ALT_FORMAT_CHECK:
			strTipText = ResStr(IDS_ARS_TIP_ALT_CHECK_FORMAT);
			break;
		case IDC_PP_PAUSE_KEEP_ACTIVE:
			strTipText = ResStr(IDS_ARS_TIP_PAUSE_KEEP_ACTIVE);
			break;
		default:
			return FALSE;
		}

		pTTT->lpszText = strTipText.GetBuffer();

		*pResult = 0;
		return TRUE;
	}

	return FALSE;
}

//
// CMpcAudioRendererStatusWnd
//

void CMpcAudioRendererStatusWnd::UpdateStatus()
{
	DLog(L"CMpcAudioRendererStatusWnd: UpdateStatus");

	if (m_pMAR) {
		m_edtDevice.SetWindowTextW(m_pMAR->GetCurrentDeviceName());

		UINT status = m_pMAR->GetMode();
		CString modeStr;
		switch (status) {
			case MODE_WASAPI_SHARED:
				modeStr = L"WASAPI Shared";
				break;
			case MODE_WASAPI_EXCLUSIVE:
				modeStr = L"WASAPI Exclusive";
				break;
			case MODE_WASAPI_EXCLUSIVE_BITSTREAM:
				CString btModeStr;
				BITSTREAM_MODE btMode = m_pMAR->GetBitstreamMode();
				switch (btMode) {
					case BITSTREAM_AC3:    btModeStr = L"AC-3";   break;
					case BITSTREAM_DTS:    btModeStr = L"DTS";    break;
					case BITSTREAM_EAC3:   btModeStr = L"E-AC-3"; break;
					case BITSTREAM_TRUEHD: btModeStr = L"TrueHD"; break;
					case BITSTREAM_DTSHD:  btModeStr = L"DTS-HD"; break;
				}

				CString msg = L"WASAPI Exclusive, Bitstream";
				if (!btModeStr.IsEmpty()) {
					msg.AppendFormat(L" [%s]", btModeStr);
				}
				modeStr = msg;
				break;
		}

		if (!modeStr.IsEmpty()) {
			auto method = m_pMAR->GetWasapiMethod();
			CString method_str;
			switch (method) {
				case WASAPI_METHOD::EVENT: method_str = L"Event"; break;
				case WASAPI_METHOD::PUSH:  method_str = L"Push";  break;
			}
			if (!method_str.IsEmpty()) {
				modeStr.AppendFormat(L", %s", method_str);
			}

			auto lowLatencyMS = m_pMAR->GetLowLatencyMS();
			if (lowLatencyMS > 0.1f) {
				modeStr.AppendFormat(L", Low Latency (%.2f ms)", lowLatencyMS);
			}
		}

		CString atmosOut, atmosSync;
		if (m_pMAR->GetAtmosStatus(atmosOut, atmosSync) == S_OK && !atmosOut.IsEmpty()) {
			modeStr = atmosOut;
		}
		m_edtMode.SetWindowTextW(modeStr);
		m_edtSync.SetWindowTextW(atmosSync);

		const bool bSpatialPcm = atmosOut.Find(L"PCM") >= 0;
		if (!atmosOut.IsEmpty() && !bSpatialPcm) {
			const bool bEac3 = atmosOut.Find(L"E-AC-3") >= 0;
			m_InputFormatText.SetWindowTextW(bEac3 ? L"E-AC-3 (bitstream)" : L"TrueHD (bitstream)");
			m_InputRateText.SetWindowTextW(L"48000");
			m_InputChannelText.SetWindowTextW(atmosOut.Find(L"Atmos") >= 0 ? L"Atmos" : L"Channels");
			m_OutputFormatText.SetWindowTextW(L"32-bit Float");
			m_OutputRateText.SetWindowTextW(L"48000");
			m_OutputChannelText.SetWindowTextW(L"Spatial objects");
			return;
		}

		if (status == MODE_WASAPI_EXCLUSIVE_BITSTREAM) {
			m_InputFormatText.SetWindowTextW(L"Bitstream");
			m_OutputFormatText.SetWindowTextW(L"Bitstream");
		}
		else {
			WAVEFORMATEX *pWfxIn, *pWfxOut;
			m_pMAR->GetStatus(&pWfxIn, &pWfxOut);
			if (pWfxIn && (pWfxOut || bSpatialPcm)) {
				auto SetText = [](WAVEFORMATEX* pwfex, CStatic& formatText, CStatic& channelText, CStatic& rateText) {
					bool bIsFloat = false;
					bool m_b24PaddedTo32bit = false;
					DWORD layout = 0;
					if (IsWaveFormatExtensible(pwfex)) {
						WAVEFORMATEXTENSIBLE* wfex = (WAVEFORMATEXTENSIBLE*)pwfex;
						layout = wfex->dwChannelMask;
						if (wfex->SubFormat == MEDIASUBTYPE_IEEE_FLOAT) {
							bIsFloat = true;
						}
						else {
							m_b24PaddedTo32bit = wfex->Samples.wValidBitsPerSample == 24 && pwfex->wBitsPerSample == 32;
						}
					}
					else {
						layout = GetDefChannelMask(pwfex->nChannels);
						if (pwfex->wFormatTag == WAVE_FORMAT_IEEE_FLOAT) {
							bIsFloat = true;
						}
					}

					CString sFormat;
					sFormat.Format(L"%u-bit %s%s", m_b24PaddedTo32bit ? 24 : pwfex->wBitsPerSample, m_b24PaddedTo32bit ? L"[padded] " : L"", bIsFloat ? L"Float" : L"Integer");

					BYTE lfe = 0;
					WORD nChannels = pwfex->nChannels;
					if (layout & SPEAKER_LOW_FREQUENCY) {
						nChannels--;
						lfe = 1;
					}

					CString sChannel;
					sChannel.Format(L"%u.%u / 0x%x", nChannels, lfe, layout);

					CString sSampleRate;
					sSampleRate.Format(L"%u", pwfex->nSamplesPerSec);

					formatText.SetWindowTextW(sFormat);
					channelText.SetWindowTextW(sChannel);
					rateText.SetWindowTextW(sSampleRate);
				};

				SetText(pWfxIn, m_InputFormatText, m_InputChannelText, m_InputRateText);
				if (bSpatialPcm) {
					m_OutputFormatText.SetWindowTextW(L"32-bit Float");
					m_OutputRateText.SetWindowTextW(L"48000");
					m_OutputChannelText.SetWindowTextW(L"Spatial objects");
				} else {
					SetText(pWfxOut, m_OutputFormatText, m_OutputChannelText, m_OutputRateText);
				}
			}
		}
	}
}

BOOL CMpcAudioRendererStatusWnd::OnWndMsg(UINT message, WPARAM wParam, LPARAM lParam, LRESULT* pResult)
{
	// each page activation receives 3 unique messages:
	// WM_WINDOWPOSCHANGING, WM_PAINT, WM_NCPAINT, which does not occur in other cases
	if (message == WM_WINDOWPOSCHANGING) {
		UpdateStatus();
	}

	return CWnd::OnWndMsg(message, wParam, lParam, pResult);
}

CMpcAudioRendererStatusWnd::CMpcAudioRendererStatusWnd()
{
}

bool CMpcAudioRendererStatusWnd::OnConnect(const std::list<CComQIPtr<IUnknown, &IID_IUnknown>>& pUnks)
{
	ASSERT(!m_pMAR);

	m_pMAR.Release();

	for (auto& pUnk : pUnks) {
		m_pMAR = pUnk;
		if (m_pMAR) {
			return true;
		}
	}

	return false;
}

void CMpcAudioRendererStatusWnd::OnDisconnect()
{
	m_pMAR.Release();
}

bool CMpcAudioRendererStatusWnd::OnActivate()
{
	CRect rect;
	const long w1 = 70;  // device, mode
	const long w2 = 305; // values
	const long w3 = 78;  // format, channels, samplerate
	const long w4 = 110; // values

	const long x1 = 10;
	const long x2 = x1 + w3;
	const long x3 = x2 + w4 + 12;
	const long x4 = x3 + w3;
	long y = 10;

	CalcTextRect(rect, x1, y, w1);
	m_txtDevice.Create(ResStr(IDS_ARS_DEVICE), WS_VISIBLE | WS_CHILD, rect, this, (UINT)IDC_STATIC);
	CalcTextRect(rect, x1+w1, y, w2);
	m_edtDevice.Create(WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_READONLY, rect, this, (UINT)IDC_STATIC);

	y += 20;
	CalcTextRect(rect, x1, y, w1);
	m_txtMode.Create(ResStr(IDS_ARS_MODE), WS_VISIBLE | WS_CHILD, rect, this, (UINT)IDC_STATIC);
	CalcTextRect(rect, x1+w1, y, w2);
	m_edtMode.Create(WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_READONLY, rect, this, (UINT)IDC_STATIC);

	y += 20;
	CalcTextRect(rect, x1, y, w1);
	m_txtSync.Create(L"Sync:", WS_VISIBLE | WS_CHILD, rect, this, (UINT)IDC_STATIC);
	CalcTextRect(rect, x1+w1, y, w2);
	m_edtSync.Create(WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_READONLY, rect, this, (UINT)IDC_STATIC);

	y += 20;
	CalcRect(rect, x1-5, y, w3+w4+7, 80);
	m_grpInput.Create(ResStr(IDS_ARS_INPUT), WS_VISIBLE | WS_CHILD | BS_GROUPBOX, rect, this, (UINT)IDC_STATIC);
	CalcRect(rect, x3-5, y, w3+w4+7, 80);
	m_grpOutput.Create(ResStr(IDS_ARS_OUTPUT), WS_VISIBLE | WS_CHILD | BS_GROUPBOX, rect, this, (UINT)IDC_STATIC);

	// Format
	y += 20;
	CalcTextRect(rect, x1, y, w3);
	m_InputFormatLabel.Create(ResStr(IDS_ARS_FORMAT), WS_VISIBLE | WS_CHILD, rect, this, (UINT)IDC_STATIC);
	CalcTextRect(rect, x2, y, w4);
	m_InputFormatText.Create(L"", WS_VISIBLE | WS_CHILD, rect, this, (UINT)IDC_STATIC);
	CalcTextRect(rect, x3, y, w3);
	m_OutputFormatLabel.Create(ResStr(IDS_ARS_FORMAT), WS_VISIBLE | WS_CHILD, rect, this, (UINT)IDC_STATIC);
	CalcTextRect(rect, x4, y, w4);
	m_OutputFormatText.Create(L"", WS_VISIBLE | WS_CHILD, rect, this, (UINT)IDC_STATIC);

	// Sample Rate
	y += 20;
	CalcTextRect(rect, x1, y, w3);
	m_InputRateLabel.Create(ResStr(IDS_ARS_SAMPLERATE), WS_VISIBLE | WS_CHILD, rect, this, (UINT)IDC_STATIC);
	CalcTextRect(rect, x2, y, w4);
	m_InputRateText.Create(L"", WS_VISIBLE | WS_CHILD, rect, this, (UINT)IDC_STATIC);
	CalcTextRect(rect, x3, y, w3);
	m_OutputRateLabel.Create(ResStr(IDS_ARS_SAMPLERATE), WS_VISIBLE | WS_CHILD, rect, this, (UINT)IDC_STATIC);
	CalcTextRect(rect, x4, y, w4);
	m_OutputRateText.Create(L"", WS_VISIBLE | WS_CHILD, rect, this, (UINT)IDC_STATIC);

	// Channel
	y += 20;
	CalcTextRect(rect, x1, y, w3);
	m_InputChannelLabel.Create(ResStr(IDS_ARS_CHANNELS), WS_VISIBLE | WS_CHILD, rect, this, (UINT)IDC_STATIC);
	CalcTextRect(rect, x2, y, w4);
	m_InputChannelText.Create(L"", WS_VISIBLE | WS_CHILD, rect, this, (UINT)IDC_STATIC);
	CalcTextRect(rect, x3, y, w3);
	m_OutputChannelLabel.Create(ResStr(IDS_ARS_CHANNELS), WS_VISIBLE | WS_CHILD, rect, this, (UINT)IDC_STATIC);
	CalcTextRect(rect, x4, y, w4);
	m_OutputChannelText.Create(L"", WS_VISIBLE | WS_CHILD, rect, this, (UINT)IDC_STATIC);

	for (CWnd* pWnd = GetWindow(GW_CHILD); pWnd; pWnd = pWnd->GetNextWindow()) {
		pWnd->SetFont(&m_font, FALSE);
	}

	UpdateStatus();

	SetDirty(false);

	return true;
}

void CMpcAudioRendererStatusWnd::OnDeactivate()
{
	m_edtDevice.SetSel(-1);
	m_edtMode.SetSel(-1);
}

BEGIN_MESSAGE_MAP(CMpcAudioRendererStatusWnd, CInternalPropertyPageWnd)
END_MESSAGE_MAP()
