#ifndef GITEN_PLATFORM_D3DMATH_H
#define GITEN_PLATFORM_D3DMATH_H

#include <rva.h>

#include <Platform/Direct3D.h>

extern D3DMATRIX g_identityMatrix;

void SetZeroMatrix(D3DMATRIX& m);
void SetTranslateMatrix(D3DMATRIX& m, D3DVALUE x, D3DVALUE y, D3DVALUE z);
void SetScaleMatrix(D3DMATRIX& m, D3DVALUE x, D3DVALUE y, D3DVALUE z);
void SetRotateXMatrix(D3DMATRIX& m, D3DVALUE degrees);
void SetRotateYMatrix(D3DMATRIX& m, D3DVALUE degrees);
void SetRotateZMatrix(D3DMATRIX& m, D3DVALUE degrees);
void MultiplyMatrix(D3DMATRIX& a, D3DMATRIX& b, D3DMATRIX& product);

void ProjectVector(D3DMATRIX* matrix, D3DVECTOR* in, D3DVECTOR* out);

void SetViewMatrix(D3DMATRIX& m, D3DVECTOR& from, D3DVECTOR& at);

void SetProjectionMatrix(D3DMATRIX& m, D3DVALUE nearPlane, D3DVALUE scale, D3DVALUE farPlane);

#endif
