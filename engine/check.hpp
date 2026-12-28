#pragma once
#include "canvas.hpp"
namespace trail {
inline void writeImage(const wchar_t* file,int w,int h, BYTE* pixels, bool alpha=false){
 ComPtr<IWICImagingFactory> f;check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&f)));
 ComPtr<IWICBitmapEncoder> enc;check(f->CreateEncoder(GUID_ContainerFormatPng,nullptr,&enc));
 ComPtr<IWICStream> stream;check(f->CreateStream(&stream));check(stream->InitializeFromFilename(file,GENERIC_WRITE));
 check(enc->Initialize(stream.Get(),WICBitmapEncoderNoCache));ComPtr<IWICBitmapFrameEncode> frame;
 check(enc->CreateNewFrame(&frame,nullptr));check(frame->Initialize(nullptr));check(frame->SetSize(w,h));
 WICPixelFormatGUID pf=GUID_WICPixelFormat32bppBGRA;check(frame->SetPixelFormat(&pf));
 check(frame->WritePixels(h,w*4,w*h*4,pixels));check(frame->Commit());check(enc->Commit());
}
inline void snap(const wchar_t* file,Surface& s){writeImage(file,s.w,s.h,s.bits);}
}
