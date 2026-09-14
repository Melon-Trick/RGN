#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <sokol_app.h>
#include <sokol_gfx.h>
#include <sokol_glue.h>
#include <vector>

#include <bts_editor/capture.h>

#if defined(_WIN32)
    #include <d3d11.h>
    #include <winerror.h>

    #include <wrl/client.h>
#elif defined(__linux__)
    #include <GL/gl.h>
#endif

namespace bts_editor {
bool captureFrame(const std::filesystem::path& path) {
    const int width = sapp_width(), height = sapp_height();
    if (width <= 0 || height <= 0)
        return false;
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(width)
                                     * static_cast<std::size_t>(height) * 4);
#if defined(_WIN32)
    using Microsoft::WRL::ComPtr;
    auto* device = static_cast<ID3D11Device*>(const_cast<void*>(sg_d3d11_device()));
    auto* context = static_cast<ID3D11DeviceContext*>(const_cast<void*>(sg_d3d11_device_context()));
    const auto swapchain = sglue_swapchain();
    auto* view = static_cast<ID3D11RenderTargetView*>(const_cast<void*>(
        swapchain.d3d11.resolve_view ? swapchain.d3d11.resolve_view : swapchain.d3d11.render_view));
    ComPtr<ID3D11Resource> resource;
    view->GetResource(&resource);
    ComPtr<ID3D11Texture2D> source;
    if (FAILED(resource.As(&source)))
        return false;
    D3D11_TEXTURE2D_DESC descriptor{};
    source->GetDesc(&descriptor);
    const bool multisampled = descriptor.SampleDesc.Count > 1;
    descriptor.SampleDesc = {1, 0};
    descriptor.BindFlags = 0;
    descriptor.MiscFlags = 0;
    ComPtr<ID3D11Texture2D> resolved;
    if (multisampled) {
        if (FAILED(device->CreateTexture2D(&descriptor, nullptr, &resolved)))
            return false;
        context->ResolveSubresource(resolved.Get(), 0, source.Get(), 0, descriptor.Format);
    }
    descriptor.Usage = D3D11_USAGE_STAGING;
    descriptor.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Texture2D> staging;
    if (FAILED(device->CreateTexture2D(&descriptor, nullptr, &staging)))
        return false;
    context->CopyResource(staging.Get(), multisampled ? resolved.Get() : source.Get());
    D3D11_MAPPED_SUBRESOURCE mapped{};
    if (FAILED(context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped)))
        return false;
    for (int y = 0; y < height; ++y) {
        const auto* row = static_cast<const std::uint8_t*>(mapped.pData)
                          + static_cast<std::size_t>(y) * mapped.RowPitch;
        for (int x = 0; x < width; ++x) {
            const auto offset = (static_cast<std::size_t>(y) * static_cast<std::size_t>(width)
                                 + static_cast<std::size_t>(x))
                                * 4;
            const bool bgra = descriptor.Format == DXGI_FORMAT_B8G8R8A8_UNORM;
            pixels[offset] = row[x * 4 + (bgra ? 2 : 0)];
            pixels[offset + 1] = row[x * 4 + 1];
            pixels[offset + 2] = row[x * 4 + (bgra ? 0 : 2)];
        }
    }
    context->Unmap(staging.Get(), 0);
#elif defined(__linux__)
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
#else
    return false;
#endif
    std::ofstream output(path, std::ios::binary);
    output << "P6\n" << width << ' ' << height << "\n255\n";
    for (int y = 0; y < height; ++y) {
#if defined(__linux__)
        const int row = height - 1 - y;
#else
        const int row = y;
#endif
        for (int x = 0; x < width; ++x) {
            const auto offset = (static_cast<std::size_t>(row) * static_cast<std::size_t>(width)
                                 + static_cast<std::size_t>(x))
                                * 4;
            output.write(reinterpret_cast<const char*>(pixels.data() + offset), 3);
        }
    }
    return static_cast<bool>(output);
}
} // namespace bts_editor
