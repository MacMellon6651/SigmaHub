#ifndef DXGICAPTURER_H
#define DXGICAPTURER_H

#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <vector>

class DXGICapturer {
public:
    DXGICapturer();
    ~DXGICapturer();

    bool init();
    bool getFrame(std::vector<unsigned char>& buffer, int& width, int& height);

private:
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    IDXGIOutputDuplication* duplication = nullptr;
};

#endif