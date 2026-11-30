#define vec2 float2
#define vec3 float3
#define vec4 float4
#define v2   float2
#define v3   float3
#define v4   float4

struct CBufferPerFrame
{
  row_major matrix View;
  row_major matrix Projection;
  float            far;
  float            near;
  float2           gbufferSize;
  float            secModTau;
  float            sdfOnEdge; // [0, 1] (128/255.0) = 0.5
  float            sdfPixelDistScale; // [0, 1] 128/5.0/255.0 = .1
};

typedef ConstantBuffer< CBufferPerFrame > CBufferPerFrameBuf;
CBufferPerFrameBuf sCBufferPerFrame : TAC_AUTO_REGISTER( b );

struct CBufferPerObject
{
  row_major matrix World;

  // Is this premultiplied alpha?
  // Is this sRGB?
  float4           Color;
};

typedef ConstantBuffer< CBufferPerObject > CBufferPerObjectBuf;
CBufferPerObjectBuf sCBufferPerObject : TAC_AUTO_REGISTER( b );

