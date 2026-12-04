/*
 * © 2026 Luca Zanutto x FLOW. Tutti i diritti riservati.
 * Questo software e la relativa documentazione sono di proprietà esclusiva del titolare.
 * È vietata la riproduzione, distribuzione, modifica o decompilazione non autorizzata.
 * Rilasciato sotto Licenza Commerciale Proprietaria.
 */

// The outputs on the graphics card (Windows, DirectX 11).
//
// Each output has its own spoutDX receiver on its own DirectX 11 device:
// spoutDX copies the sender's shared texture into a texture of ours (on the
// GPU, under Spout's access lock), and a quad draws it into the window's
// swap chain, fitted, filled or pixel for pixel, black around it. Nothing
// is read back to the CPU.

#include "gpu_view.h"

#include "SpoutDX.h"

#include <QGuiApplication>
#include <QMouseEvent>
#include <QPaintEngine>
#include <QResizeEvent>
#include <QScreen>

#include <d3d11.h>
#include <d3dcompiler.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>

using Microsoft::WRL::ComPtr;

namespace flowspout::app {

namespace {

// A triangle over the whole viewport, the texture on it, opaque.
const char kShader[] = R"(
Texture2D tex : register(t0);
SamplerState smp : register(s0);
struct VsOut { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOut vs(uint id : SV_VertexID) {
    VsOut o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}
float4 ps(VsOut i) : SV_Target {
    return float4(tex.Sample(smp, i.uv).rgb, 1);
}
)";

ComPtr<ID3DBlob> compile(const char* entry, const char* target) {
    ComPtr<ID3DBlob> code, errors;
    if (FAILED(D3DCompile(kShader, sizeof(kShader) - 1, "fsv_output", nullptr, nullptr, entry, target,
                          D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors)))
        return nullptr;
    return code;
}

class GpuViewWin : public GpuView {
public:
    explicit GpuViewWin(const QString& sender, QWidget* parent) : GpuView(parent), m_name(sender.toStdString()) {
        setAttribute(Qt::WA_NativeWindow);
        setAttribute(Qt::WA_PaintOnScreen);
        setAttribute(Qt::WA_NoSystemBackground);
        setAttribute(Qt::WA_OpaquePaintEvent);
        setAutoFillBackground(false);
    }

    ~GpuViewWin() override {
        m_srv.Reset();
        m_rtv.Reset();
        m_swap.Reset();
        m_spout.ReleaseReceiver();
        m_spout.CloseDirectX11();
    }

    bool init() {
        if (!m_spout.OpenDirectX11()) return false;
        m_device = m_spout.GetDX11Device();
        m_context = m_spout.GetDX11Context();
        if (!m_device || !m_context) return false;
        char adapter[256] = {}, display[256] = {};
        if (m_spout.GetAdapterInfo(adapter, display, 256)) m_adapter = QString::fromLocal8Bit(adapter);
        m_spout.SetReceiverName(m_name.c_str());

        const ComPtr<ID3DBlob> vs = compile("vs", "vs_4_0");
        const ComPtr<ID3DBlob> ps = compile("ps", "ps_4_0");
        if (!vs || !ps) return false;
        if (FAILED(m_device->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, &m_vs))) return false;
        if (FAILED(m_device->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &m_ps))) return false;
        D3D11_SAMPLER_DESC sd = {};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        if (FAILED(m_device->CreateSamplerState(&sd, &m_linear))) return false;
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
        if (FAILED(m_device->CreateSamplerState(&sd, &m_point))) return false;
        return true;
    }

    bool render(bool onlyIfNew) override {
        const bool ok = m_spout.ReceiveTexture();
        if (ok && m_spout.IsUpdated()) {
            // Connected, or the sender changed size or format.
            m_srv.Reset();
            m_size = QSize(int(m_spout.GetSenderWidth()), int(m_spout.GetSenderHeight()));
            if (ID3D11Texture2D* t = m_spout.GetSenderTexture()) m_device->CreateShaderResourceView(t, nullptr, &m_srv);
            m_dirty = true;
        }
        if (!ok && m_connected) {
            m_srv.Reset();
            m_dirty = true;
        }
        m_connected = ok;
        if (ok) m_fps = m_spout.GetSenderFps();
        const bool fresh = ok && m_srv && m_spout.IsFrameNew();
        if (onlyIfNew && !fresh && !m_dirty) return false;
        m_dirty = false;
        draw();
        return fresh;
    }

    bool connected() const override { return m_connected; }
    QSize senderSize() const override { return m_size; }
    double senderFps() const override { return m_fps; }

    QPaintEngine* paintEngine() const override { return nullptr; }

protected:
    void paintEvent(QPaintEvent*) override {
        m_dirty = true;
        render(false);
    }
    void resizeEvent(QResizeEvent* e) override {
        QWidget::resizeEvent(e);
        m_dirty = true;
        resizeSwapChain();
        render(false);
    }
    void mouseDoubleClickEvent(QMouseEvent* e) override {
        emit doubleClicked();
        QWidget::mouseDoubleClickEvent(e);
    }

private:
    QSize pixels() const {
        const double dpr = devicePixelRatioF();
        return QSize(std::max(1, int(width() * dpr + 0.5)), std::max(1, int(height() * dpr + 0.5)));
    }

    bool makeSwapChain() {
        if (m_swap) return true;
        ComPtr<IDXGIDevice> dxgiDevice;
        ComPtr<IDXGIAdapter> adapter;
        ComPtr<IDXGIFactory2> factory;
        if (FAILED(m_device->QueryInterface(IID_PPV_ARGS(&dxgiDevice)))) return false;
        if (FAILED(dxgiDevice->GetAdapter(&adapter))) return false;
        if (FAILED(adapter->GetParent(IID_PPV_ARGS(&factory)))) return false;
        const QSize px = pixels();
        DXGI_SWAP_CHAIN_DESC1 d = {};
        d.Width = UINT(px.width());
        d.Height = UINT(px.height());
        d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        d.SampleDesc.Count = 1;
        d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        d.BufferCount = 2;
        d.Scaling = DXGI_SCALING_STRETCH;
        d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        d.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
        const HWND hwnd = reinterpret_cast<HWND>(winId());
        if (FAILED(factory->CreateSwapChainForHwnd(m_device, hwnd, &d, nullptr, nullptr, &m_swap))) {
            // Older Windows: the blit model.
            d.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
            d.BufferCount = 1;
            if (FAILED(factory->CreateSwapChainForHwnd(m_device, hwnd, &d, nullptr, nullptr, &m_swap))) return false;
        }
        // Alt+Enter is ours (F11), not DXGI's.
        factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);
        m_swapSize = px;
        m_hwnd = hwnd;
        return makeTarget();
    }

    bool makeTarget() {
        m_rtv.Reset();
        ComPtr<ID3D11Texture2D> back;
        if (FAILED(m_swap->GetBuffer(0, IID_PPV_ARGS(&back)))) return false;
        return SUCCEEDED(m_device->CreateRenderTargetView(back.Get(), nullptr, &m_rtv));
    }

    void resizeSwapChain() {
        if (!m_swap) return;
        const QSize px = pixels();
        if (px == m_swapSize) return;
        m_rtv.Reset();
        m_context->OMSetRenderTargets(0, nullptr, nullptr);
        m_context->Flush();
        if (FAILED(m_swap->ResizeBuffers(0, UINT(px.width()), UINT(px.height()), DXGI_FORMAT_UNKNOWN, 0))) {
            m_swap.Reset();
            return;
        }
        m_swapSize = px;
        makeTarget();
    }

    void draw() {
        if (!isVisible()) return;
        if (m_swap && reinterpret_cast<HWND>(winId()) != m_hwnd) {
            // The window was made again (its flags changed): a new swap chain for it.
            m_rtv.Reset();
            m_swap.Reset();
        }
        if (!makeSwapChain() || !m_rtv) return;
        if (pixels() != m_swapSize) resizeSwapChain();
        if (!m_rtv) return;
        const float black[4] = {0, 0, 0, 1};
        ID3D11RenderTargetView* rtv = m_rtv.Get();
        m_context->OMSetRenderTargets(1, &rtv, nullptr);
        m_context->ClearRenderTargetView(rtv, black);
        if (m_srv && !m_size.isEmpty()) {
            const double aw = m_swapSize.width(), ah = m_swapSize.height();
            const double iw = m_size.width(), ih = m_size.height();
            double scale = 1;
            if (m_fit == 0) scale = std::min(aw / iw, ah / ih);
            else if (m_fit == 1) scale = std::max(aw / iw, ah / ih);
            D3D11_VIEWPORT vp = {};
            vp.Width = float(iw * scale);
            vp.Height = float(ih * scale);
            vp.TopLeftX = float(std::floor((aw - vp.Width) / 2));
            vp.TopLeftY = float(std::floor((ah - vp.Height) / 2));
            vp.MaxDepth = 1;
            m_context->RSSetViewports(1, &vp);
            m_context->IASetInputLayout(nullptr);
            m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            m_context->VSSetShader(m_vs.Get(), nullptr, 0);
            m_context->PSSetShader(m_ps.Get(), nullptr, 0);
            ID3D11ShaderResourceView* srv = m_srv.Get();
            m_context->PSSetShaderResources(0, 1, &srv);
            ID3D11SamplerState* smp = (m_fit == 2 || scale == 1) ? m_point.Get() : m_linear.Get();
            m_context->PSSetSamplers(0, 1, &smp);
            m_context->Draw(3, 0);
            ID3D11ShaderResourceView* none = nullptr;
            m_context->PSSetShaderResources(0, 1, &none);
        }
        // On the next vertical blank; the frame rate lock paces the calls.
        m_swap->Present(1, 0);
    }

    std::string m_name;
    spoutDX m_spout;
    ID3D11Device* m_device = nullptr;          // spoutDX's
    ID3D11DeviceContext* m_context = nullptr;  // spoutDX's
    ComPtr<IDXGISwapChain1> m_swap;
    ComPtr<ID3D11RenderTargetView> m_rtv;
    ComPtr<ID3D11ShaderResourceView> m_srv;
    ComPtr<ID3D11VertexShader> m_vs;
    ComPtr<ID3D11PixelShader> m_ps;
    ComPtr<ID3D11SamplerState> m_linear, m_point;
    QSize m_swapSize, m_size;
    HWND m_hwnd = nullptr;
    double m_fps = 0;
    bool m_connected = false;
    bool m_dirty = true;
};

} // namespace

GpuView* GpuView::create(const QString& sender, QWidget* parent) {
    const QString platform = QGuiApplication::platformName();
    if (platform != QLatin1String("windows")) return nullptr; // offscreen (tests), minimal
    if (qEnvironmentVariableIntValue("FSV_NO_GPU")) return nullptr;
    auto* v = new GpuViewWin(sender, parent);
    if (!v->init()) {
        delete v;
        return nullptr;
    }
    return v;
}

} // namespace flowspout::app
