// Render.cpp: the item drawn as in the 0.97d client's inventory.
//
// Port of the client's reconstructed source (_publico_97d/Source/Client/Main/src), with time stopped
// (WorldTime = 0) because the image is static:
//   - RenderItemInBox (ZzzInventory.cpp, 0x004DD280): the point of the box where the model sits, by type, and
//     the models swapped by level (0x1CB, 0x1C9, 0x1D5, 0x1B3).
//   - RenderItem3D (ZzzInventory.cpp, 0x004DCA60): angles, BodyHeight and scale by type; the armor
//     (0x270..0x30F) uses the Player.bmd skeleton; the point sits at 0.1 of the way between the camera and
//     the screen point (VectorMA with MousePosition).
//   - RenderInterface3D (ZzzInterface.cpp, 0x004BB660) and gluPerspective2 / CreateScreenVector
//     (ZzzOpenglUtil.cpp): 1-degree perspective, camera at the origin (identity matrix), near 20,
//     far 2000 (CameraViewFar of MoveMainCamera, ZzzScene.cpp), virtual screen of 640x480.
//   - ItemObjectAttribute (ZzzObject.cpp, 0x004FE180): BlendMesh and the mesh light by type.
//   - RenderPartObject (ZzzObject.cpp, 0x005009E0), ModelLevelExcellentEffect (0x004FFB20),
//     RenderPartObjectBody (0x004FF6C0), RenderPartObjectBodyColor / Color2 (0x004FF9C0 / 0x004FFA90),
//     PartObjectColor / PartObjectColor2 (ZzzObject.cpp): the color and the chrome / metal / bright
//     passes by level (+7 to +11) and the excellent pulse.
//   - BMD::Animation / Transform / RenderBody / RenderMesh (ZzzBMD.cpp, 0x0043F070 / 0x0043F4F0 /
//     0x00440E00 / 0x0043FD50): the bones at frame 0 of action 0, vertices and normals, and the drawing
//     in GL_TRIANGLES with the client's modes (texture, chrome, chrome2, metal, bright, lightmap, blend mesh).
//   - Enable/DisableAlphaBlend, EnableAlphaTest, EnableAlphaBlendMinus, EnableLightMap, DisableTexture
//     (ZzzOpenglUtil.cpp): the blend, cull, alpha test and depth mask states; glAlphaFunc
//     GREATER 0.25 (OpenGL's initial state, ZzzOpenglUtil.cpp).
//   - AngleMatrix, AngleQuaternion, QuaternionMatrix, R_ConcatTransforms, VectorTransform/Rotate
//     (ZzzMathLib.cpp).
//   - The background: RenderItemsBoxes (ZzzInventory.cpp, 0x004DEE20: Item_box without an item, InventoryBox2 with
//     an item, tiles of 20) and RenderEquipmentBox (0x004DDC10: the texture of each slot), tinted by
//     InventoryColor (0x004DDA90); the textures from OpenImages (ZzzOpenData.cpp).
// What is not reproduced (animation or particle effects): the item's spin under the mouse (Select), the
// excellent and chrome pulse (the WorldTime = 0 phase stays), the sprites and rays of models 0x316,
// 0x362, 0x363 and 0x365, and the luminosity that varies with time (g_Luminosity stays at 0.6).
//
// The OpenGL is Windows' 1.1 (opengl32.dll), on a DIB (PFD_DRAW_TO_BITMAP), with no window and no driver:
// it works on any machine. The drawing is done with 2x supersampling and scaled down.

#include "Render.h"

#include <GL/gl.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstring>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <thread>

#include "Modelo.h"
#include "zoneui.h"

#pragma comment(lib, "opengl32.lib")

namespace render {

bool Chave::operator<(const Chave& o) const
{
	const int a[] = { tipo, nivel, exc ? 1 : 0, celulasW, celulasH, lugar, estado, u, ocupado ? 1 : 0 };
	const int b[] = { o.tipo, o.nivel, o.exc ? 1 : 0, o.celulasW, o.celulasH, o.lugar, o.estado, o.u, o.ocupado ? 1 : 0 };
	return std::lexicographical_compare(a, a + 9, b, b + 9);
}

namespace {

using modelo::Bmd;
typedef float Mat34[3][4];

constexpr int kSS = 2;					// supersampling
constexpr int kMargem = 40;				// margin around the item box, in client pixels (the tunic's
										// Great Sorcerer, 8 8, goes 30 below the box)
constexpr int kMaxCache = 800;
constexpr float kPi = 3.14159265358979323846f;

// RenderBody flags (ZzzBMD.h)
enum
{
	RENDER_COLOR = 0x1, RENDER_TEXTURE = 0x2, RENDER_CHROME = 0x4, RENDER_METAL = 0x8, RENDER_LIGHTMAP = 0x10,
	RENDER_BRIGHT = 0x40, RENDER_DARK = 0x80, RENDER_EXTRA = 0x100, RENDER_CHROME2 = 0x200,
};

// Special textures (OpenBasicData, ZzzOpenData.cpp 0x0050B220)
enum { TEX_CHROME = -10, TEX_CHROME1 = -11, TEX_CHROME2 = -12, TEX_SHINY = -13, TEX_SKIN = -20, TEX_HIDE = -21 };

//---------------------------------------------------------------------------------------------
// Math (ZzzMathLib.cpp)

void AngleMatrix(const float* a, Mat34 m)
{
	const double ay = a[2] * (kPi * 2 / 360), ap = a[1] * (kPi * 2 / 360), ar = a[0] * (kPi * 2 / 360);
	const float sy = (float)sin(ay), sp = (float)sin(ap), cp = (float)cos(ap), sr = (float)sin(ar), cr = (float)cos(ar);
	const double cy = cos(ay);
	m[0][3] = m[1][3] = m[2][3] = 0;
	m[0][0] = (float)(cp * cy);
	m[1][0] = cp * sy;
	m[2][0] = -sp;
	m[0][1] = (float)(sr * sp * cy + cr * -sy);
	m[1][1] = (float)(sr * sp * sy + cr * cy);
	m[2][1] = sr * cp;
	m[0][2] = (float)(cr * sp * cy + -sr * -sy);
	m[1][2] = (float)(cr * sp * sy + -sr * cy);
	m[2][2] = cr * cp;
}

void AngleQuaternion(const float* a, float* q)
{
	double ang = a[2] * 0.5;
	const float sy = (float)sin(ang);
	const double cy = cos(ang);
	ang = a[1] * 0.5;
	const float sp = (float)sin(ang);
	const double cp = cos(ang);
	ang = a[0] * 0.5;
	const float sr = (float)sin(ang);
	const double cr = cos(ang);
	q[0] = (float)(sr * cp * cy - cr * sp * sy);
	q[1] = (float)(cr * sp * cy + sr * cp * sy);
	q[2] = (float)(cr * cp * sy - sr * sp * cy);
	q[3] = (float)(sr * sp * sy + cr * cp * cy);
}

void QuaternionMatrix(const float* q, Mat34 m)
{
	m[0][0] = (float)(1.0 - 2.0 * q[1] * q[1] - 2.0 * q[2] * q[2]);
	m[1][0] = (float)(2.0 * q[0] * q[1] + 2.0 * q[3] * q[2]);
	m[2][0] = (float)(2.0 * q[0] * q[2] - 2.0 * q[3] * q[1]);
	m[0][1] = (float)(2.0 * q[0] * q[1] - 2.0 * q[3] * q[2]);
	m[1][1] = (float)(1.0 - 2.0 * q[0] * q[0] - 2.0 * q[2] * q[2]);
	m[2][1] = (float)(2.0 * q[1] * q[2] + 2.0 * q[3] * q[0]);
	m[0][2] = (float)(2.0 * q[0] * q[2] + 2.0 * q[3] * q[1]);
	m[1][2] = (float)(2.0 * q[1] * q[2] - 2.0 * q[3] * q[0]);
	m[2][2] = (float)(1.0 - 2.0 * q[0] * q[0] - 2.0 * q[1] * q[1]);
}

void Concat(const Mat34 a, const Mat34 b, Mat34 o)
{
	for (int i = 0; i < 3; ++i)
	{
		for (int j = 0; j < 3; ++j)
			o[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j];
		o[i][3] = a[i][0] * b[0][3] + a[i][1] * b[1][3] + a[i][2] * b[2][3] + a[i][3];
	}
}

void VTransform(const float* v, const Mat34 m, float* o)
{
	o[0] = v[1] * m[0][1] + v[2] * m[0][2] + v[0] * m[0][0] + m[0][3];
	o[1] = v[0] * m[1][0] + v[1] * m[1][1] + v[2] * m[1][2] + m[1][3];
	o[2] = v[0] * m[2][0] + v[1] * m[2][1] + v[2] * m[2][2] + m[2][3];
}

void VRotate(const float* v, const Mat34 m, float* o)
{
	o[0] = v[1] * m[0][1] + v[2] * m[0][2] + v[0] * m[0][0];
	o[1] = v[0] * m[1][0] + v[1] * m[1][1] + v[2] * m[1][2];
	o[2] = v[0] * m[2][0] + v[1] * m[2][1] + v[2] * m[2][2];
}

void Vec(float a, float b, float c, float* v) { v[0] = a; v[1] = b; v[2] = c; }

//---------------------------------------------------------------------------------------------
// Drawing thread state

struct Tex { GLuint id = 0; int componentes = 3; };

struct Contexto
{
	std::wstring dataDir;
	HDC dc = nullptr;
	HBITMAP dib = nullptr, dibOld = nullptr;
	HGLRC rc = nullptr;
	uint32_t* bits = nullptr;
	int w = 0, h = 0;
	bool semOpenGL = false;		// the context could not be created: does not try again (each try leaked a DIB)
	std::map<int, std::unique_ptr<Bmd>> modelos;
	std::set<int> modelosFalhos;
	std::map<std::string, Tex> texturas;		// key: lowercase relative path
	std::map<int, std::vector<Tex>> texModelo;	// texture of each mesh of the model
};

// What goes into the queue and what comes back.
struct Entrada
{
	HBITMAP bmp = nullptr;
	bool pronto = false, falhou = false, naFila = false;
	unsigned long long uso = 0;
	std::vector<HWND> avisar;
};

std::mutex g_mx;
std::condition_variable g_cv;
std::map<Chave, Entrada> g_cache;
std::deque<Chave> g_fila;
std::vector<std::wstring> g_msgs;
std::set<std::wstring> g_msgsVistas;
std::thread g_thread;
bool g_sair = false, g_ativo = false;
std::wstring g_data;
unsigned long long g_relogio = 0;
double g_msTotal = 0;
int g_desenhadas = 0;
std::set<int> g_tiposFalhos;

void Msg(const std::wstring& m)
{
	std::lock_guard<std::mutex> l(g_mx);
	if (g_msgsVistas.insert(m).second)
		g_msgs.push_back(m);
}

std::wstring Larga(const std::string& s)
{
	std::wstring w;
	for (char c : s)
		w += (wchar_t)(unsigned char)c;
	return w;
}

//---------------------------------------------------------------------------------------------
// Textures and models (in the drawing thread)

GLuint SobeTextura(const modelo::Textura& t, GLint filtro, GLint wrap)
{
	GLuint id = 0;
	glGenTextures(1, &id);
	glBindTexture(GL_TEXTURE_2D, id);
	glTexImage2D(GL_TEXTURE_2D, 0, t.componentes == 4 ? 4 : 3, t.largura, t.altura, 0, GL_RGBA, GL_UNSIGNED_BYTE, t.rgba.data());
	glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filtro);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filtro);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
	return id;
}

// One texture per path relative to Data (already loaded, reuse it: FindTextureByName).
Tex Textura(Contexto& c, const std::string& rel, GLint filtro, GLint wrap)
{
	std::string k = rel;
	std::transform(k.begin(), k.end(), k.begin(), [](char ch) { return (char)tolower((unsigned char)ch); });
	auto it = c.texturas.find(k);
	if (it != c.texturas.end())
		return it->second;
	Tex t;
	modelo::Textura img;
	if (modelo::CarregaTextura(c.dataDir, rel, img))
	{
		t.id = SobeTextura(img, filtro, wrap);
		t.componentes = img.componentes;
	}
	c.texturas[k] = t;
	return t;
}

const Bmd* Modelo(Contexto& c, int indice)
{
	auto it = c.modelos.find(indice);
	if (it != c.modelos.end())
		return it->second.get();
	if (c.modelosFalhos.count(indice))
		return nullptr;
	const std::string arq = modelo::ArquivoModelo(indice);
	if (arq.empty())
	{
		c.modelosFalhos.insert(indice);
		return nullptr;
	}
	auto b = std::make_unique<Bmd>();
	std::string erro;
	if (!modelo::CarregaBmd(c.dataDir + L"\\" + Larga(arq), *b, erro))
	{
		c.modelosFalhos.insert(indice);
		Msg(L"3D: " + Larga(arq) + L": " + Larga(erro));
		return nullptr;
	}
	// The meshes' textures (OpenModelTextures): "ski" and "level" become skin (hidden in the inventory:
	// HideSkin), "hid" disappears. The model's folder first; if it is not there, the other one (the client finds the texture
	// already loaded by name, from any folder).
	std::vector<Tex> tex;
	const std::string pasta = modelo::PastaTexturas(indice);
	const std::string outra = pasta == "Item\\" ? "Player\\" : "Item\\";
	for (const modelo::Malha& m : b->malhas)
	{
		const std::string& n = m.arquivoTextura;
		Tex t;
		if (n.compare(0, 3, "ski") == 0 || n.compare(0, 5, "level") == 0)
			t.id = 0, t.componentes = TEX_SKIN;
		else if (n.compare(0, 3, "hid") == 0)
			t.id = 0, t.componentes = TEX_HIDE;
		else
		{
			t = Textura(c, pasta + n, GL_NEAREST, GL_REPEAT);
			if (!t.id)
				t = Textura(c, outra + n, GL_NEAREST, GL_REPEAT);
			if (!t.id)
				Msg(L"3D: " + Larga(arq) + L": " + ZuiTr(L"texture not found: ", L"textura não achada: ", L"textura no encontrada: ", L"không thấy texture: ") + Larga(n));
		}
		tex.push_back(t);
	}
	c.texModelo[indice] = tex;
	// OpenItemModels (end): meshes that chrome does not paint.
	struct { int m, malha; } kNone[] = { { 0x1F0, 1 }, { 0x19A, 1 }, { 0x236, 2 }, { 0x1D6, 1 }, { 0x3BC, 1 } };
	for (auto& n : kNone)
		if (n.m == indice && n.malha < (int)b->malhas.size())
			b->malhas[n.malha].noneBlendMesh = true;
	const Bmd* r = b.get();
	c.modelos[indice] = std::move(b);
	return r;
}

//---------------------------------------------------------------------------------------------
// OpenGL states (ZzzOpenglUtil.cpp), without the client's state cache

void DisableAlphaBlend() { glDisable(GL_BLEND); glEnable(GL_CULL_FACE); glDepthMask(GL_TRUE); glDisable(GL_ALPHA_TEST); glEnable(GL_TEXTURE_2D); }
void EnableAlphaTest() { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDisable(GL_CULL_FACE); glDepthMask(GL_TRUE); glEnable(GL_ALPHA_TEST); glEnable(GL_TEXTURE_2D); }
void EnableAlphaBlend() { glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE); glDisable(GL_CULL_FACE); glDepthMask(GL_FALSE); glDisable(GL_ALPHA_TEST); glEnable(GL_TEXTURE_2D); }
void EnableAlphaBlendMinus() { glEnable(GL_BLEND); glBlendFunc(GL_ZERO, GL_ONE_MINUS_SRC_COLOR); glDisable(GL_CULL_FACE); glDepthMask(GL_FALSE); glDisable(GL_ALPHA_TEST); glEnable(GL_TEXTURE_2D); }
void EnableLightMap() { glEnable(GL_BLEND); glBlendFunc(GL_ZERO, GL_SRC_COLOR); glEnable(GL_CULL_FACE); glDepthMask(GL_TRUE); glDisable(GL_ALPHA_TEST); glEnable(GL_TEXTURE_2D); }
void DisableTexture() { glDepthMask(GL_TRUE); glDisable(GL_ALPHA_TEST); glDisable(GL_TEXTURE_2D); }

//---------------------------------------------------------------------------------------------
// The transformed model (BMD::Animation + Transform) and the drawing (RenderBody / RenderMesh)

struct Inst
{
	Contexto* c = nullptr;
	const Bmd* b = nullptr;
	int indice = 0;
	std::vector<std::vector<std::array<float, 3>>> vert, norm;
	float bodyLight[3] = { 1, 1, 1 };
	int streamMesh = -1;
};

// BMD::Animation at frame 0 of action 0, without interpolation (the two frames are the same).
void Animacao(const Bmd& b, const float* angulo, float bodyHeight, std::vector<std::array<float, 12>>& ossos)
{
	ossos.assign(b.ossos.size(), {});
	Mat34 pai;
	AngleMatrix(angulo, pai);
	for (size_t i = 0; i < b.ossos.size(); ++i)
	{
		const modelo::Osso& o = b.ossos[i];
		if (o.dummy)
			continue;
		float q[4];
		AngleQuaternion(o.rotacao, q);
		Mat34 m;
		QuaternionMatrix(q, m);
		if (i == 0 && b.acao0LockPositions)
		{
			m[0][3] = o.posicao[0];
			m[1][3] = o.posicao[1];
			m[2][3] = o.posicao[2] + bodyHeight;
		}
		else
		{
			m[0][3] = o.posicao[0];
			m[1][3] = o.posicao[1];
			m[2][3] = o.posicao[2];
		}
		Mat34& saida = *reinterpret_cast<Mat34*>(ossos[i].data());
		if (o.pai < 0 || o.pai >= (int)b.ossos.size())
			Concat(pai, m, saida);
		else
			Concat(*reinterpret_cast<Mat34*>(ossos[o.pai].data()), m, saida);
	}
}

// BMD::Transform with Translate: vertex * BodyScale + BodyOrigin; normals only rotated.
void Transforma(Inst& in, const std::vector<std::array<float, 12>>& ossos, float escala, const float* origem)
{
	const Bmd& b = *in.b;
	in.vert.assign(b.malhas.size(), {});
	in.norm.assign(b.malhas.size(), {});
	for (size_t i = 0; i < b.malhas.size(); ++i)
	{
		const modelo::Malha& m = b.malhas[i];
		in.vert[i].resize(m.vertices.size());
		for (size_t j = 0; j < m.vertices.size(); ++j)
		{
			const int no = m.vertices[j].no;
			float o[3] = { 0, 0, 0 };
			if (no >= 0 && no < (int)ossos.size())
				VTransform(m.vertices[j].pos, *reinterpret_cast<const Mat34*>(ossos[no].data()), o);
			for (int k = 0; k < 3; ++k)
				in.vert[i][j][k] = o[k] * escala + origem[k];
		}
		in.norm[i].resize(m.normais.size());
		for (size_t j = 0; j < m.normais.size(); ++j)
		{
			const int no = m.normais[j].no;
			float o[3] = { 0, 0, 1 };
			if (no >= 0 && no < (int)ossos.size())
				VRotate(m.normais[j].normal, *reinterpret_cast<const Mat34*>(ossos[no].data()), o);
			for (int k = 0; k < 3; ++k)
				in.norm[i][j][k] = o[k];
		}
	}
}

void Liga(Contexto& c, int tex)
{
	switch (tex)
	{
	case TEX_CHROME: glBindTexture(GL_TEXTURE_2D, Textura(c, "Effect\\Chrome01.jpg", GL_LINEAR, GL_REPEAT).id); break;
	case TEX_CHROME1: glBindTexture(GL_TEXTURE_2D, Textura(c, "Effect\\bab2.jpg", GL_LINEAR, GL_REPEAT).id); break;
	case TEX_CHROME2: glBindTexture(GL_TEXTURE_2D, Textura(c, "Effect\\Chrome02.jpg", GL_NEAREST, GL_CLAMP).id); break;
	case TEX_SHINY: glBindTexture(GL_TEXTURE_2D, Textura(c, "Effect\\Shiny01.jpg", GL_LINEAR, GL_CLAMP).id); break;
	default: break;
	}
}

// BMD::RenderMesh (ZzzBMD.cpp, 0x0043FD50). MeshTexture: -1 or one of the TEX_*.
void RenderMesh(Inst& in, int i, int flag, float alpha, int blendMesh, float blendLight, float u, float v, int meshTexture)
{
	const modelo::Malha& m = in.b->malhas[i];
	if (m.triangulos.empty())
		return;
	// IndexTexture[m->Texture] (RenderMesh): the mesh uses the texture at position m->Texture, not its own.
	const std::vector<Tex>& tabela = in.c->texModelo[in.indice];
	static const Tex kSem;
	const Tex& tm = (m.textura >= 0 && m.textura < (int)tabela.size()) ? tabela[m.textura] : kSem;
	if (tm.componentes == TEX_HIDE)
		return;
	if (tm.componentes == TEX_SKIN && meshTexture == -1)
		return;	// HideSkin (RenderPartObject passa true)
	const float wave = 0.f;		// (int)WorldTime % 10000 * 0.0001f with WorldTime 0
	int stream = in.streamMesh;
	if (m.script && m.sStream)
		stream = i;
	const bool enableWave = (i == blendMesh || i == stream) && (u != 0.f || v != 0.f);
	if (i == in.streamMesh)
		glColor3fv(in.bodyLight);
	const bool tem4 = (meshTexture == -1) && tm.componentes == 4;

	enum { R_TEXTURE, R_CHROME, R_COLOR, R_BRIGHT } render;
	std::vector<std::array<float, 2>> chrome;
	if (flag & RENDER_COLOR)
	{
		render = R_COLOR;
		if (flag & RENDER_BRIGHT) EnableAlphaBlend();
		else if (flag & RENDER_DARK) EnableAlphaBlendMinus();
		else DisableAlphaBlend();
		DisableTexture();
		glColor3fv(in.bodyLight);
	}
	else if (flag & (RENDER_CHROME | RENDER_METAL | RENDER_CHROME2))
	{
		if ((m.script && m.sNoneBlend) || m.noneBlendMesh)
			return;
		render = R_CHROME;
		const float wave2 = (float)((double)(0 % 5000) * 0.00024f - 0.4f);
		chrome.resize(m.normais.size());
		for (size_t j = 0; j < m.normais.size(); ++j)
		{
			const auto& n = in.norm[i][j];
			if (flag & RENDER_CHROME2)
			{
				chrome[j][0] = (float)(((double)n[2] + n[0]) * 0.8f + (double)wave2 * 2.f);
				chrome[j][1] = (float)(((double)n[1] + n[0]) + (double)wave2 * 3.f);
			}
			else if (flag & RENDER_CHROME)
			{
				chrome[j][0] = (float)((double)n[2] * 0.5f + wave);
				chrome[j][1] = (float)((double)wave * 2.f + (double)n[1] * 0.5f);
			}
			else
			{
				chrome[j][0] = (float)((double)n[2] * 0.5f + 0.2f);
				chrome[j][1] = (float)(((double)n[1] + 1.f) * 0.5f);
			}
		}
		if (flag & RENDER_BRIGHT)
		{
			// With Alpha < 0.99 the BodyLight is multiplied by Alpha in the model itself (it stays like that).
			if (alpha < 0.99f)
				Vec(in.bodyLight[0] * alpha, in.bodyLight[1] * alpha, in.bodyLight[2] * alpha, in.bodyLight);
			EnableAlphaBlend();
		}
		else if (flag & RENDER_DARK) EnableAlphaBlendMinus();
		else if (flag & RENDER_LIGHTMAP) EnableLightMap();
		else DisableAlphaBlend();
		if ((flag & RENDER_CHROME2) && meshTexture == -1) Liga(*in.c, TEX_CHROME2);
		else if ((flag & RENDER_CHROME) && meshTexture == -1) Liga(*in.c, TEX_CHROME);
		else if ((flag & RENDER_METAL) && meshTexture == -1) Liga(*in.c, TEX_SHINY);
		else if (meshTexture != -1) Liga(*in.c, meshTexture);
		else glBindTexture(GL_TEXTURE_2D, tm.id);
	}
	else if (blendMesh <= -2 || m.textura == blendMesh)
	{
		render = R_TEXTURE;
		if (meshTexture != -1) Liga(*in.c, meshTexture); else glBindTexture(GL_TEXTURE_2D, tm.id);
		if (flag & RENDER_DARK) EnableAlphaBlendMinus(); else EnableAlphaBlend();
		glColor3f(in.bodyLight[0] * blendLight, in.bodyLight[1] * blendLight, in.bodyLight[2] * blendLight);
	}
	else if (flag & RENDER_TEXTURE)
	{
		render = R_TEXTURE;
		if (meshTexture != -1) Liga(*in.c, meshTexture); else glBindTexture(GL_TEXTURE_2D, tm.id);
		if (flag & RENDER_BRIGHT) EnableAlphaBlend();
		else if (flag & RENDER_DARK) EnableAlphaBlendMinus();
		else if (tem4) EnableAlphaTest();
		else DisableAlphaBlend();
	}
	else if (flag & RENDER_BRIGHT)
	{
		if (tem4)
			return;
		render = R_BRIGHT;
		EnableAlphaBlend();
		DisableTexture();
		glDepthMask(GL_FALSE);
	}
	else
		render = R_TEXTURE;

	(void)alpha;
	glBegin(GL_TRIANGLES);
	for (const modelo::Triangulo& t : m.triangulos)
	{
		for (int k = 0; k < t.poligono && k < 4; ++k)
		{
			const int vi = t.vertice[k];
			if (vi < 0 || vi >= (int)in.vert[i].size())
				continue;
			if (render == R_TEXTURE)
			{
				const int ti = t.tex[k];
				if (ti >= 0 && ti < (int)m.texCoords.size())
				{
					const modelo::TexCoord& tc = m.texCoords[ti];
					if (enableWave)
						glTexCoord2f(tc.u + u, tc.v + v);
					else
						glTexCoord2f(tc.u, tc.v);
				}
			}
			else if (render == R_CHROME)
			{
				glColor3fv(in.bodyLight);
				const int ni = t.normal[k];
				if (ni >= 0 && ni < (int)chrome.size())
					glTexCoord2f(chrome[ni][0], chrome[ni][1]);
			}
			glVertex3fv(in.vert[i][vi].data());
		}
	}
	glEnd();
}

// BMD::RenderBody (ZzzBMD.cpp, 0x00440E00)
void RenderBody(Inst& in, int flag, float alpha, int blendMesh, float blendLight, float u, float v, int hiddenMesh, int texture)
{
	if (in.b->malhas.empty())
		return;
	glColor3fv(in.bodyLight);	// LightEnable false: the color is the BodyLight
	for (int i = 0; i < (int)in.b->malhas.size(); ++i)
	{
		const modelo::Malha& m = in.b->malhas[i];
		if (m.script)
		{
			if (!m.sHidden && i != hiddenMesh)
			{
				if (m.sBright)
					blendMesh = i;
				RenderMesh(in, i, flag, alpha, blendMesh, blendLight, u, v, texture);
			}
		}
		else if (i != hiddenMesh)
			RenderMesh(in, i, flag, alpha, blendMesh, blendLight, u, v, texture);
	}
}

//---------------------------------------------------------------------------------------------
// Color and level passes (ZzzObject.cpp)

constexpr int MODEL_SWORD = 0x190, MODEL_SPEAR = 0x1F0, MODEL_BOW = 0x210, MODEL_STAFF = 0x230;
constexpr int MODEL_MONSTER01 = 0x14A;	// only for the PartObjectColor tests; never an item here

void PartObjectColor(int type, float alpha, float bright, float* light)
{
	int cor = 0;
	if (type == MODEL_SPEAR + 9)
		cor = 1;
	else if (type == MODEL_BOW + 5 || type == MODEL_BOW + 13)
		cor = 5;
	else if (type == MODEL_SWORD + 14 || type == MODEL_STAFF + 5 || (type >= 0x369 && type < 0x36B))
		cor = 2;
	else if (type == MODEL_BOW + 17)
		cor = 9;
	else if (type == 0x31E)
		cor = 2;
	else
	{
		const int it = type - modelo::kModelItem;
		if (it / 32 >= 7 && it / 32 <= 11)
		{
			switch (it % 32)
			{
			case 1: cor = 1; break;
			case 3: cor = 3; break;
			case 4: cor = 5; break;
			case 6: cor = 6; break;
			case 9: cor = 2; break;
			case 12: cor = 2; break;
			case 13: cor = 4; break;
			case 14: cor = 5; break;
			case 15: cor = 7; break;
			case 16: cor = 10; break;
			case 17: cor = 9; break;
			case 18: cor = 11; break;
			case 19: cor = 9; break;
			case 20: cor = 9; break;
			}
		}
	}
	const double l = (double)alpha * bright;
	switch (cor)
	{
	case 0: light[2] = 0; light[0] = (float)l; light[1] = (float)(l * 0.5f); break;
	case 1: light[2] = 0; light[0] = (float)l; light[1] = (float)(l * 0.2f); break;
	case 2: case 3: light[0] = 0; light[1] = (float)(l * 0.5f); light[2] = (float)l; break;
	case 4: light[0] = 0; light[1] = (float)(l * 0.8f); light[2] = (float)(l * 0.4f); break;
	case 5: light[0] = light[1] = light[2] = (float)l; break;
	case 6: Vec((float)(l * 0.6f), (float)(l * 0.8f), (float)(l * 0.4f), light); break;
	case 7: Vec((float)(l * 0.9f), (float)(l * 0.8f), (float)l, light); break;
	case 8: Vec((float)(l * 0.8f), (float)(l * 0.8f), (float)l, light); break;
	case 9: Vec((float)(l * 0.5f), (float)(l * 0.5f), (float)(l * 0.8f), light); break;
	case 10: Vec((float)(l * 0.75f), (float)(l * 0.65f), (float)(l * 0.5f), light); break;
	case 11: Vec((float)l, (float)(l * 0.2f), (float)(l * 0.2f), light); break;
	}
}

void PartObjectColor2(int type, float alpha, float bright, float* light)
{
	int cor = 0;
	if (type == MODEL_BOW + 5 || type == MODEL_BOW + 13 || type == MODEL_SWORD + 14 || type == MODEL_STAFF + 5)
		cor = 2;
	else if (type == MODEL_SWORD + 18 || type == MODEL_BOW + 17 || type == MODEL_STAFF + 9)
		cor = 17;	// no case handles 17: the light stays as it came (binary behavior)
	else
	{
		const int it = type - modelo::kModelItem;
		if (it / 32 >= 7 && it / 32 <= 11)
		{
			switch (it % 32)
			{
			case 4: case 14: case 15: case 17: cor = 1; break;
			case 18: cor = 2; break;
			default: cor = 0; break;
			}
		}
	}
	const double l = (double)alpha * bright;
	switch (cor)
	{
	case 0: light[0] = (float)(l * light[0]); light[1] = (float)(l * light[1]); light[2] = (float)(l * light[2]); break;
	case 1: light[2] = 0; light[0] = (float)(l * light[0]); light[1] = (float)(l * light[1] * 0.5f); break;
	case 2: light[0] = 0; light[1] = (float)(l * light[1] * 0.5f); light[2] = (float)(l * light[2]); break;
	}
}

struct Obj
{
	int type = 0;
	int blendMesh = -1, hiddenMesh = -1;
	float blendMeshLight = 1.f, u = 0.f, v = 0.f, alpha = 1.f;
};

// ItemObjectAttribute (ZzzObject.cpp, 0x004FE180): only BlendMesh and the mesh light. WorldTime 0:
// sin(0) = 0; rand() stays 0.
void ItemObjectAttribute(Obj& o)
{
	const int t = o.type;
	switch (t)
	{
	case 0x235: o.blendMesh = 2; break;
	case 0x195: case 0x19D: o.blendMesh = 1; break;
	case 0x19A: case 0x1D6: case 0x1F0: o.blendMesh = 1; o.blendMeshLight = 0.7f; break;
	case 0x19E: o.blendMesh = 1; o.blendMeshLight = 0.7f; break;
	case 0x1D4: o.blendMesh = 1; o.blendMeshLight = 0.8f; break;
	case 0x1D5: o.blendMesh = 0; break;
	case 0x216: case 0x21D: case 0x21E: o.blendMesh = -2; o.blendMeshLight = 0.7f; break;
	case 0x220: o.blendMesh = -2; o.blendMeshLight = 0.9f; break;
	case 0x230: o.blendMesh = 2; break;
	case 0x313: o.blendMesh = 0; break;
	case 0x236: o.blendMesh = -2; o.blendMeshLight = 0.7f; break;
	case 0x237: o.blendMesh = 1; o.blendMeshLight = 0.f; break;
	case 0x238: o.blendMesh = -2; o.blendMeshLight = 0.9f; break;
	case 0x25B: case 0x25C: case 0x25D: o.blendMesh = 1; o.blendMeshLight = 0.7f; break;
	case 0x25E: o.blendMesh = 1; break;
	case 0x310: o.blendMesh = 0; break;
	case 0x318: case 0x319: case 0x31A: case 0x31B: o.blendMesh = 0; break;
	case 0x330: o.blendMesh = 1; break;
	}
}

void RenderPartObjectBody(Inst& in, Obj& o, int type, float alpha, int renderType)
{
	if (type == 0x29F || type == 0x2DF || type == 0x2BF || type == 0x2FF)
	{
		Vec(1, 1, 1, in.bodyLight);
		RenderBody(in, RENDER_TEXTURE | RENDER_CHROME, o.alpha, o.blendMesh, o.blendMeshLight, o.u, o.v, o.hiddenMesh, TEX_CHROME1);
		Vec(1, 1, 1, in.bodyLight);
		RenderBody(in, RENDER_TEXTURE, o.alpha, o.blendMesh, o.blendMeshLight, o.u, o.v, o.hiddenMesh, -1);
	}
	else if (type == 0x2A4 || type == 0x2E4 || type == 0x2C4 || type == 0x304)
	{
		Vec(0.85f, 0.85f, 1.2f, in.bodyLight);
		RenderBody(in, RENDER_TEXTURE | RENDER_CHROME, o.alpha, o.blendMesh, o.blendMeshLight, o.u, o.v, o.hiddenMesh, TEX_CHROME1);
		Vec(1, 1, 1, in.bodyLight);
		RenderBody(in, RENDER_TEXTURE, o.alpha, o.blendMesh, o.blendMeshLight, o.u, o.v, o.hiddenMesh, -1);
	}
	else if (type == 0x316)
	{
		Vec(0.8f, 0.6f, 1.f, in.bodyLight);
		RenderBody(in, RENDER_CHROME | RENDER_BRIGHT, o.alpha, o.blendMesh, 0.5f, o.u, o.v, o.hiddenMesh, TEX_CHROME1);
		Vec(1, 1, 1, in.bodyLight);
		RenderBody(in, RENDER_TEXTURE, o.alpha, o.blendMesh, o.blendMeshLight, o.u, o.v, o.hiddenMesh, -1);
	}
	else if (type == 0x1A3 && in.b->malhas.size() >= 2)
	{
		Vec(1, 1, 1, in.bodyLight);
		RenderMesh(in, 0, RENDER_TEXTURE | RENDER_METAL, alpha, 0, o.blendMeshLight, o.u, o.v, -1);
		Vec(1, 1, 1, in.bodyLight);
		RenderMesh(in, 0, RENDER_TEXTURE | RENDER_LIGHTMAP, alpha, 0, o.blendMeshLight, o.u, 0.f, TEX_CHROME);
		RenderMesh(in, 1, RENDER_TEXTURE, alpha, 0, o.blendMeshLight, o.u, o.v, -1);
	}
	else if ((type == 0x222 || type == 0x23A) && in.b->malhas.size() >= 2)
	{
		Vec(1, 1, 1, in.bodyLight);
		RenderMesh(in, 1, RENDER_TEXTURE | RENDER_METAL, alpha, 1, o.blendMeshLight, o.u, o.v, -1);
		Vec(1, 1, 1, in.bodyLight);
		RenderMesh(in, 1, RENDER_TEXTURE | RENDER_LIGHTMAP, 1.f, 1, o.blendMeshLight, o.u, 0.f, TEX_CHROME);
		RenderMesh(in, 0, RENDER_TEXTURE, alpha, -1, o.blendMeshLight, o.u, o.v, -1);
	}
	else
		RenderBody(in, renderType, alpha, o.blendMesh, o.blendMeshLight, o.u, o.v, -1, -1);
}

void RenderPartObjectBodyColor(Inst& in, Obj& o, int type, float alpha, int renderType, float bright, int texture)
{
	if ((renderType & RENDER_LIGHTMAP) == RENDER_LIGHTMAP)
		Vec(1, 1, 1, in.bodyLight);
	else
		PartObjectColor(type, alpha, bright, in.bodyLight);
	const int hidden = (type == MODEL_STAFF + 5) ? 1 : -1;
	RenderBody(in, renderType & ~RENDER_EXTRA, alpha, o.blendMesh, o.blendMeshLight, o.u, o.v, hidden, texture);
}

void RenderPartObjectBodyColor2(Inst& in, Obj& o, int type, float alpha, int renderType, float bright, int texture)
{
	if ((renderType & RENDER_LIGHTMAP) == RENDER_LIGHTMAP)
		Vec(1, 1, 1, in.bodyLight);
	else
		PartObjectColor2(type, alpha, bright, in.bodyLight);
	const int hidden = (type == MODEL_STAFF + 5) ? 1 : -1;
	RenderBody(in, renderType & ~RENDER_EXTRA, alpha, o.blendMesh, o.blendMeshLight, o.u, o.v, hidden, texture);
}

// ModelLevelExcellentEffect (ZzzObject.cpp, 0x004FFB20), without shadow and without the sprites.
void NivelExcellent(Inst& in, Obj& o, int type, const float* light, float alpha, int itemLevel, int option1, int renderType)
{
	int level = (itemLevel >> 3) & 15;
	switch (type)
	{
	case 0x217: case 0x21F: level = level < 1 ? 0 : level + level + 1; break;
	case 0x361: case 0x362: case 0x363: level += level; break;
	case 0x317: case 0x31C: case 0x31D: case 0x31E: case 0x320: case 0x321: case 0x322: case 0x323: case 0x364: case 0x3B9:
		level = 9; break;
	case 0x31F: case 0x333: case 0x33A: case 0x35C: case 0x35D: case 0x35E: case 0x360: case 0x366: case 0x369: case 0x36A:
	case 0x3B3: case 0x3B4: case 0x3BC:
		level = 8; break;
	case 0x3BD: level = level + level - 15; break;
	default:
		if ((type >= 0x310 && type <= 0x316) || type == 0x31B || (type >= 0x324 && type <= 0x332) ||
			(type >= 0x334 && type <= 0x339) || (type >= 0x33B && type <= 0x35B) || type == 0x35F ||
			type == 0x3B7 || type == 0x3B8 || type == 0x3BA || type == 0x3BB || type == 0x3BE || type == 0x3BF)
			level = 0;
		break;
	}

	if (o.type == 0x1F9)
	{
		Vec(0.5f, 0.5f, 1.5f, in.bodyLight);
		in.streamMesh = 0;
		RenderBody(in, RENDER_TEXTURE, o.alpha, o.blendMesh, o.blendMeshLight, o.u, o.v, o.hiddenMesh, TEX_CHROME);
		in.streamMesh = -1;
	}
	else if (o.type == 0x33F)
	{
		switch (level)
		{
		case 0: Vec(0, 0.5f, 1, in.bodyLight); break;
		case 1: Vec(1, 0.2f, 0, in.bodyLight); break;
		case 2: Vec(1, 0.8f, 0, in.bodyLight); break;
		case 3: Vec(0.6f, 0.8f, 0.4f, in.bodyLight); break;
		}
		RenderBody(in, RENDER_METAL, o.alpha, o.blendMesh, o.blendMeshLight, o.u, o.v, o.hiddenMesh, TEX_CHROME1);
		RenderBody(in, RENDER_CHROME | RENDER_BRIGHT, o.alpha, o.blendMesh, o.blendMeshLight, o.u, o.v, o.hiddenMesh, TEX_CHROME1);
		return;
	}
	else if (o.type == 0x3BE)
	{
		Vec(0.9f, 0.9f, 0.9f, in.bodyLight);
		RenderBody(in, RENDER_TEXTURE, o.alpha, o.blendMesh, o.blendMeshLight, o.u, o.v, o.hiddenMesh, -1);
		RenderBody(in, RENDER_CHROME | RENDER_BRIGHT, 0.5f, o.blendMesh, o.blendMeshLight, o.u, o.v, -1, TEX_CHROME1);
		return;
	}
	else if (o.type == 0x341)
	{
		Vec(0.9f, 0.1f, 0.1f, in.bodyLight);
		o.u = 0.f;	// sin(World * 0.0001f) with map 0
		o.v = 0.f;
		in.streamMesh = 0;
		RenderBody(in, RENDER_TEXTURE, o.alpha, o.blendMesh, o.blendMeshLight, o.u, o.v, o.hiddenMesh, TEX_CHROME);
		in.streamMesh = -1;
		Vec(0.9f, 0.9f, 0.9f, in.bodyLight);
		RenderBody(in, RENDER_TEXTURE, o.alpha, o.blendMesh, o.blendMeshLight, o.u, o.v, o.hiddenMesh, -1);
		return;
	}
	else if (o.type == 0x342)
	{
		Vec(0.8f, 0.8f, 0.8f, in.bodyLight);
		RenderBody(in, RENDER_TEXTURE | RENDER_BRIGHT, 1.f, 0, 0.7f, o.u, o.v, o.hiddenMesh, -1);
		return;
	}
	else if (o.type == 0x361)
	{
		o.blendMesh = 1;
		const double lum = 15.65;	// sin(0) * 10 + 15.65
		o.blendMeshLight = (float)lum;
		o.alpha = 2.f;
		o.v = 0.f;
	}
	else if (o.type == 0x315)
		o.blendMeshLight = 0.25f;
	else if (o.type == 0x314)
		o.blendMeshLight = 1.1f;

	const float lum = 0.6f;	// g_Luminosity = sin(Angle) * 0.15f + 0.6f (ZzzScene.cpp), frozen at phase 0
	float l[3];
	if (level < 3 || o.type == 0x35F)
	{
		Vec(light[0], light[1], light[2], in.bodyLight);
		RenderPartObjectBody(in, o, type, alpha, renderType);
	}
	else if (level < 5)
	{
		Vec(lum, lum * 0.6f, lum * 0.6f, l);
		Vec(l[0] * light[0], l[1] * light[1], l[2] * light[2], in.bodyLight);
		RenderPartObjectBody(in, o, type, alpha, renderType);
	}
	else if (level < 7)
	{
		Vec(lum * 0.5f, lum * 0.7f, lum, l);
		Vec(l[0] * light[0], l[1] * light[1], l[2] * light[2], in.bodyLight);
		RenderPartObjectBody(in, o, type, alpha, renderType);
	}
	else if (level < 9)
	{
		Vec(light[0] * 0.8f, light[1] * 0.8f, light[2] * 0.8f, in.bodyLight);
		RenderPartObjectBody(in, o, type, alpha, renderType);
		RenderPartObjectBodyColor(in, o, type, alpha, RENDER_CHROME | RENDER_BRIGHT, 1.f, -1);
	}
	else if (level < 11)
	{
		Vec(light[0] * 0.9f, light[1] * 0.9f, light[2] * 0.9f, in.bodyLight);
		RenderPartObjectBody(in, o, type, alpha, renderType);
		RenderPartObjectBodyColor(in, o, type, alpha, RENDER_CHROME | RENDER_BRIGHT | (renderType & RENDER_EXTRA), 1.f, -1);
		RenderPartObjectBodyColor(in, o, type, alpha, RENDER_METAL | RENDER_BRIGHT | (renderType & RENDER_EXTRA), 1.f, -1);
	}
	else if (level < 12)
	{
		Vec(light[0] * 0.9f, light[1] * 0.9f, light[2] * 0.9f, in.bodyLight);
		RenderPartObjectBody(in, o, type, alpha, renderType);
		RenderPartObjectBodyColor2(in, o, type, 1.f, RENDER_CHROME2 | RENDER_BRIGHT | (renderType & RENDER_EXTRA), 1.f, -1);
		RenderPartObjectBodyColor(in, o, type, alpha, RENDER_METAL | RENDER_BRIGHT | (renderType & RENDER_EXTRA), 1.f, -1);
		RenderPartObjectBodyColor(in, o, type, alpha, RENDER_CHROME | RENDER_BRIGHT | (renderType & RENDER_EXTRA), 1.f, -1);
	}
	// level >= 12: the binary does not draw the body (only the excellent below).

	if ((option1 & 63) > 0 && (o.type < 0x310 || o.type > 0x330))
	{
		// The pulse (sin(WorldTime * 0.002) + 1) * 0.5 at phase 0: 0.5.
		const double p = 0.5;
		Vec((float)p, (float)(p * 0.3f), (float)(1.f - p), in.bodyLight);
		RenderBody(in, RENDER_TEXTURE | RENDER_BRIGHT, 1.f, o.blendMesh, o.blendMeshLight, o.u, o.v, -1, -1);
	}
}

//---------------------------------------------------------------------------------------------
// RenderItem3D and RenderItemInBox (ZzzInventory.cpp)

int IsBowModel3D(int t) { return t == 0x221 || (t >= 0x223 && t < 0x22A); }	// StubSpider.cpp 0x08B6939D
int IsBowItemBox(int t) { return t == 0x91 || (t >= 0x93 && t < 0x9A); }		// StubSpider.cpp 0x08B693E7

// The box point (fraction of width and height) and the model, by type and level (RenderItemInBox).
// Returns the model index and the level to pass on (-1 = the "ItemLevel < 0" of the 0x1B3 swaps); -2: nothing.
int PontoDaCaixa(int type, int level, float& fx, float& fy, int& itemLevel)
{
	itemLevel = level;
	fx = 0.5f; fy = 0.6f;
	if (type >= 0 && type < 0x20) { fx = 0.8f; fy = 0.85f; }
	else if (type >= 0x20 && type < 0x60) { fx = 0.8f; fy = 0.7f; }
	else if (type >= 0x60 && type < 0x80) { fx = 0.6f; fy = 0.65f; }
	else if (IsBowItemBox(type)) { fx = 0.5f; fy = 0.5f; }
	else if (type >= 0x88 && type < 0xA0) { fx = 0.7f; fy = 0.7f; }
	else if (type >= 0xA0 && type < 0xC0) { fx = 0.6f; fy = 0.55f; }
	else if (type >= 0xC0 && type < 0xE0) { fx = 0.5f; fy = 0.6f; }
	else if (type >= 0xE0 && type < 0x100) { fx = 0.5f; fy = 0.8f; }
	else if (type >= 0x100 && type < 0x120)
	{
		fx = 0.5f;
		fy = (type == 0x102 || type == 0x104) ? 1.05f : (type == 0x103 ? 1.1f : 0.8f);
	}
	else if (type >= 0x120 && type < 0x180) { fx = 0.5f; fy = 0.9f; }
	else if (type == 0x1AE || type == 0x1AF) { fx = 0.6f; fy = 1.f; }
	else if (type == 0x1B0 || type == 0x1B1) { fx = 0.5f; fy = 0.9f; }
	else if (type == 0x1B2) { fx = 0.5f; fy = 0.75f; }
	else if (type == 0x1B3)
	{
		switch (level >> 3)
		{
		case 0: fx = 0.5f; fy = 0.5f; break;
		case 1: fx = 0.7f; fy = 0.8f; break;
		case 2: fx = 0.7f; fy = 0.7f; break;
		default: return -2;
		}
	}
	else if (type >= 0x1A0 && type < 0x1C0) { fx = 0.5f; fy = 0.7f; }
	else if (type == 0x1CC) { fx = 0.5f; fy = 0.5f; }
	else if (type == 0x1CB) { fx = 0.5f; fy = ((level & ~7) == 0x18) ? 0.5f : 0.95f; }
	else if (type == 0x1C9) { fx = 0.5f; fy = ((level & ~7) == 8) ? 0.8f : 0.95f; }
	else if (type == 0x1D1 || type == 0x1D2 || type == 0x1D3) { fx = 0.5f; fy = 0.5f; }
	else if (type == 0x1D5)
	{
		switch (level >> 3)
		{
		case 0: fx = 0.5f; fy = 0.5f; break;
		case 1: fx = 0.4f; fy = 0.8f; break;
		default: fx = 0.f; fy = 0.f; break;	// no offset: the corner of the box (RenderItemInBox)
		}
	}
	else if (type >= 0x1D6 && type < 0x1D9) { fx = 0.5f; fy = 0.95f; }
	else if (type >= 0x1D9 && type < 0x1DB) { fx = 0.5f; fy = 0.9f; }
	else if (type == 0x183) { fx = 0.5f; fy = 0.45f; }
	else if (type == 0x184) { fx = 0.5f; fy = 0.4f; }
	else if (type == 0x185) { fx = 0.5f; fy = 0.75f; }
	else if (type == 0x186) { fx = 0.5f; fy = 0.55f; }
	else if (type >= 0x1C0 && type < 0x1E0) { fx = 0.5f; fy = 0.95f; }

	if (type == 0x1CB)
	{
		const int lv = level & ~7;
		if (lv == 0x8) return 0x3B7;
		if (lv == 0x10) return 0x3B8;
		if (lv == 0x18) return 0x3B9;
		if (lv == 0x28) return 0x3BB;
		if (lv == 0x30) return 0x3BC;
		if (lv >= 0x40 && lv <= 0x60) return 0x3BD;
	}
	else if (type == 0x1C9)
	{
		if ((level & ~7) == 8) return 0x3BA;
	}
	else if (type == 0x1D5)
		return ((level >> 3) - 1 != 0) ? 0x365 : 0x3BE;
	else if (type == 0x1B3)
	{
		itemLevel = -1;
		switch (level >> 3)
		{
		case 0: return 0x23A;
		case 1: return 0x1A3;
		case 2: return 0x222;
		}
		return -2;
	}
	return type + modelo::kModelItem;
}

// Angles, BodyHeight and scale from RenderItem3D.
void PoseDoItem(int Type, int ItemLevel, float* ang, float& bodyHeight, float& scale, int& tipoEsqueleto, int& tipoModelo)
{
	const int Level = (ItemLevel >> 3) & 15;
	if (Type == 0x217 || Type == 0x21F) Vec(0, 270, 15, ang);
	else if (IsBowModel3D(Type)) Vec(0, 90, 15, ang);
	else if (Type >= 0x218 && Type < 0x230) Vec(90, 180, 20, ang);
	else if (Type >= 0x190 && Type < 0x250) Vec(180, 270, 0, ang), ang[2] = 15.f;
	else if (Type >= 0x250 && Type < 0x270) Vec(270, 270, 0, ang);
	else if (Type == 0x333) Vec(-90, -90, 0, ang);
	else if (Type == 0x340 || Type == 0x341) Vec(270, -10, 0, ang);
	else if (Type == 0x342) Vec(290, 0, 0, ang);
	else if (Type == 0x3BE) Vec(-90, -20, -20, ang);
	else if (Type >= 0x33C && Type < 0x350 && Type != 0x33E && Type != 0x33F) Vec(360, 0, 0, ang);
	else if (Type == 0x35C)
	{
		if (Level == 0) Vec(180, 0, 0, ang);
		else if (Level == 1) Vec(270, 90, 0, ang);
		else if (Level == 2) Vec(90, 0, 0, ang);
		else Vec(0, 0, 0, ang);
	}
	else if (Type == 0x3B8) Vec(270, 180, 0, ang);
	else if (Type == 0x3B9) Vec(270, 90, 0, ang);
	else if (Type == 0x3BA) Vec(270, 0, 0, ang);
	else Vec(270, Type == 0x364 ? 0.f : -10.f, 0, ang);

	tipoEsqueleto = Type;
	tipoModelo = Type;
	if (Type >= 0x270 && Type < 0x310)
		tipoEsqueleto = modelo::kModelPlayer;
	else if (Type == 0x35C)
	{
		if (Level == 0) tipoEsqueleto = tipoModelo = 0x3B3;
		else if (Level == 2) tipoEsqueleto = tipoModelo = 0x3B4;
	}

	if (Type >= 0x270 && Type < 0x290) bodyHeight = -160.f;
	else if (Type >= 0x290 && Type < 0x2B0) bodyHeight = -100.f;
	else if (Type >= 0x2D0 && Type < 0x2F0) bodyHeight = -70.f;
	else if (Type >= 0x2B0 && Type < 0x2D0) bodyHeight = -50.f;
	else bodyHeight = 0.f;

	if (Type >= 0x270 && Type < 0x310)
	{
		if (Type < 0x2B0) scale = 0.0039f;
		else if (Type >= 0x2D0 && Type < 0x2F0) scale = 0.0038f;
		else if (Type >= 0x2B0 && Type < 0x2D0) scale = 0.0033f;
		else scale = 0.0032f;
	}
	else if (Type == 0x316) scale = 0.0015f;
	else if (Type >= 0x310 && Type < 0x330) scale = 0.002f;
	else if (Type == 0x365) scale = 0.002f;
	else if (Type == 0x3BE) scale = 0.0015f;
	else if (Type == 0x340) scale = 0.002f;
	else if (Type == 0x341) scale = 0.0018f;
	else if (Type == 0x342) scale = 0.0018f;
	else if (Type == 0x1A3) scale = ItemLevel >= 0 ? 0.0025f : 0.001f;
	else if (Type == 0x23A) scale = ItemLevel >= 0 ? 0.0022f : 0.001f;
	else if (Type == 0x222) scale = ItemLevel >= 0 ? 0.0025f : 0.0015f;
	else if (Type >= 0x366 && Type < 0x369) scale = 0.0025f;
	else if (Type >= 0x369 && Type < 0x36B) scale = 0.0028f;
	else if (Type == 0x33E || Type == 0x33F) scale = 0.003f;
	else if (Type >= 0x350 && Type < 0x370) scale = 0.0035f;
	else if (Type >= 0x1F0 && Type < 0x210) scale = 0.0021f;
	else if (Type >= 0x230 && Type < 0x250) scale = 0.0022f;
	else if (Type == 0x21F) scale = 0.0011f;
	else if (Type == 0x217) scale = 0.0012f;
	else if (Type == 0x3B9) scale = 0.0039f;
	else if (Type == 0x3BB) scale = 0.0015f;
	else if (Type == 0x3BC) scale = 0.0019f;
	else if (Type == 0x3BD) scale = 0.001f;
	else scale = 0.0025f;
}

// The two-handed wing at the Z angle: the item's TwoHand (Width >= 2 in the client's Item.bmd).
bool DuasMaos(int Type);

//---------------------------------------------------------------------------------------------
// Background (RenderItemsBoxes / RenderEquipmentBox), in pixel coordinates with y down

void Tinge(int estado)
{
	switch (estado)
	{
	case E_VAZIO: glColor3f(1, 1, 1); break;
	case E_OCUPADO: glColor3f(0.8f, 0.8f, 0.8f); break;
	case E_SOB: glColor3f(0.6f, 0.7f, 1.f); break;
	default: glColor3f(1.f, 0.2f, 0.1f); break;
	}
}

void Quad(Contexto& c, const char* tex, float x, float y, float w, float h, float uw, float vh)
{
	const Tex t = Textura(c, tex, GL_NEAREST, GL_CLAMP);
	glBindTexture(GL_TEXTURE_2D, t.id);
	glBegin(GL_QUADS);
	glTexCoord2f(0, 0); glVertex2f(x, y);
	glTexCoord2f(0, vh); glVertex2f(x, y + h);
	glTexCoord2f(uw, vh); glVertex2f(x + w, y + h);
	glTexCoord2f(uw, 0); glVertex2f(x + w, y);
	glEnd();
}

struct Lugar { int x, y, w, h; const char* tex; float uw, vh; };
// RenderEquipmentBox: position from (OffX + 15, OffY + 46), size, texture and coordinates.
const Lugar kLugares[12] = {
	{ 0, 43, 40, 60, "Interface\\Item_Weapon01.jpg", 0.625f, 0.9375f },	// 0 right weapon
	{ 119, 43, 40, 60, "Interface\\Item_Weapon02.jpg", 0.625f, 0.9375f },	// 1 left weapon / shield
	{ 60, 0, 40, 40, "Interface\\Item_Cap.jpg", 0.625f, 0.625f },			// 2 helm
	{ 60, 43, 40, 60, "Interface\\Item_Upper.jpg", 0.625f, 0.9375f },		// 3 armor
	{ 60, 106, 40, 40, "Interface\\Item_Lower.jpg", 0.625f, 0.625f },		// 4 pants
	{ 0, 106, 40, 40, "Interface\\Item_Gloves.jpg", 0.625f, 0.625f },		// 5 gloves
	{ 119, 106, 40, 40, "Interface\\Item_Boots.jpg", 0.625f, 0.625f },		// 6 boots
	{ 100, 0, 60, 40, "Interface\\Item_Wing.jpg", 0.9375f, 0.625f },		// 7 wing
	{ 0, 0, 40, 40, "Interface\\Item_Fairy.jpg", 0.625f, 0.625f },			// 8 helper
	{ 40, 43, 20, 20, "Interface\\Item_NeckLace.jpg", 0.625f, 0.625f },	// 9 pendant
	{ 40, 106, 20, 20, "Interface\\Item_Ring.jpg", 0.625f, 0.625f },		// 10 ring
	{ 100, 106, 20, 20, "Interface\\Item_Ring.jpg", 0.625f, 0.625f },		// 11 ring
};

//---------------------------------------------------------------------------------------------
// One image

bool GaranteContexto(Contexto& c, int w, int h)
{
	if (c.rc && c.w >= w && c.h >= h)
		return true;
	if (c.semOpenGL)
		return false;
	// The generic OpenGL stays bound to the bitmap the context was born with: swapping the DIB under it ruins
	// the drawing. It starts big (1024) and, if that is still not enough, redoes everything (context, DC, DIB and textures).
	const int nw = std::max(w, std::max(c.w, 1024)), nh = std::max(h, std::max(c.h, 1024));
	if (c.rc)
	{
		wglMakeCurrent(nullptr, nullptr);
		wglDeleteContext(c.rc);
		c.rc = nullptr;
		SelectObject(c.dc, c.dibOld);
		DeleteDC(c.dc);
		c.dc = nullptr;
		DeleteObject(c.dib);
		c.dib = nullptr;
		c.texturas.clear();
		c.texModelo.clear();
		c.modelos.clear();
		c.modelosFalhos.clear();
	}
	BITMAPINFO bi{};
	bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
	bi.bmiHeader.biWidth = nw;
	bi.bmiHeader.biHeight = nh;		// bottom to top, like OpenGL
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	void* bits = nullptr;
	HBITMAP dib = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
	if (!dib)
		return false;
	// Failed before the context existed: frees the DC and the DIB (otherwise ~4 MB stayed behind per item)
	// and does not try again.
	auto falha = [&c, dib]() {
		if (c.dc)
		{
			SelectObject(c.dc, c.dibOld);
			DeleteDC(c.dc);
			c.dc = nullptr;
		}
		c.dibOld = nullptr;
		DeleteObject(dib);
		c.semOpenGL = true;
		return false;
	};
	if (!c.dc)
	{
		c.dc = CreateCompatibleDC(nullptr);
		if (!c.dc)
			return falha();
		c.dibOld = (HBITMAP)SelectObject(c.dc, dib);
		PIXELFORMATDESCRIPTOR pfd{};
		pfd.nSize = sizeof(pfd);
		pfd.nVersion = 1;
		pfd.dwFlags = PFD_DRAW_TO_BITMAP | PFD_SUPPORT_OPENGL | PFD_SUPPORT_GDI;
		pfd.iPixelType = PFD_TYPE_RGBA;
		pfd.cColorBits = 32;
		pfd.cDepthBits = 32;
		pfd.iLayerType = PFD_MAIN_PLANE;
		const int pf = ChoosePixelFormat(c.dc, &pfd);
		if (!pf || !SetPixelFormat(c.dc, pf, &pfd))
			return falha();
		c.rc = wglCreateContext(c.dc);
		if (!c.rc)
			return falha();
	}
	c.dib = dib;
	c.bits = static_cast<uint32_t*>(bits);
	c.w = nw;
	c.h = nh;
	return wglMakeCurrent(c.dc, c.rc) != FALSE;
}

// Reads the frame from the OpenGL DIB (bottom to top) with the supersampling average, in RGB.
void LeQuadro(const Contexto& c, int pw, int ph, int fw, int fh, std::vector<uint8_t>& rgb)
{
	rgb.assign((size_t)fw * fh * 3, 0);
	for (int y = 0; y < fh; ++y)
		for (int x = 0; x < fw; ++x)
		{
			unsigned s[3] = { 0, 0, 0 };
			for (int dy = 0; dy < kSS; ++dy)
				for (int dx = 0; dx < kSS; ++dx)
				{
					const int sxp = std::min(x * kSS + dx, pw - 1);
					const int syp = std::min(y * kSS + dy, ph - 1);
					const uint32_t p = c.bits[(size_t)(ph - 1 - syp) * c.w + sxp];
					s[0] += p & 0xFF;
					s[1] += (p >> 8) & 0xFF;
					s[2] += (p >> 16) & 0xFF;
				}
			for (int k = 0; k < 3; ++k)
				rgb[((size_t)y * fw + x) * 3 + k] = (uint8_t)(s[k] / (kSS * kSS));
		}
}

HBITMAP NovoDib(int fw, int fh, uint32_t*& o)
{
	BITMAPINFO bi{};
	bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
	bi.bmiHeader.biWidth = fw;
	bi.bmiHeader.biHeight = -fh;
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	void* out = nullptr;
	HBITMAP r = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &out, nullptr, 0);
	o = static_cast<uint32_t*>(out);
	return r;
}

// The background (type -1): the equipment slot or the cells, tinted like the client. Opaque DIB.
HBITMAP DesenhaFundo(Contexto& c, const Chave& k)
{
	int bw, bh;
	if (k.lugar >= 0)
		bw = kLugares[k.lugar].w, bh = kLugares[k.lugar].h;
	else
		bw = k.celulasW * 20, bh = k.celulasH * 20;
	const double K = k.u / 20.0 * kSS;
	const int pw = (int)lround(bw * K), ph = (int)lround(bh * K);
	if (pw <= 0 || ph <= 0 || !GaranteContexto(c, pw, ph))
		return nullptr;
	glViewport(0, 0, pw, ph);
	glClearColor(0, 0, 0, 1);
	glDepthMask(GL_TRUE);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glOrtho(0, bw, bh, 0, -1, 1);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glDisable(GL_BLEND);
	glDisable(GL_ALPHA_TEST);
	glEnable(GL_TEXTURE_2D);
	Tinge(k.estado);
	if (k.lugar >= 0)
	{
		const Lugar& l = kLugares[k.lugar];
		Quad(c, l.tex, 0, 0, (float)bw, (float)bh, l.uw, l.vh);
	}
	else
		for (int y = 0; y < k.celulasH; ++y)
			for (int x = 0; x < k.celulasW; ++x)
			{
				if (k.ocupado)
					Quad(c, "Interface\\InventoryBox2.jpg", x * 20.f, y * 20.f, 20, 20, 0.625f, 0.6666667f);
				else
					Quad(c, "Interface\\Item_box.jpg", x * 20.f, y * 20.f, 20, 20, 1.f, 1.f);
			}
	glFinish();
	const int fw = (int)lround(bw * k.u / 20.0), fh = (int)lround(bh * k.u / 20.0);
	std::vector<uint8_t> rgb;
	LeQuadro(c, pw, ph, fw, fh, rgb);
	uint32_t* o = nullptr;
	HBITMAP r = NovoDib(fw, fh, o);
	if (!r)
		return nullptr;
	for (size_t i = 0; i < (size_t)fw * fh; ++i)
		o[i] = 0xFF000000u | ((uint32_t)rgb[i * 3 + 2] << 16) | ((uint32_t)rgb[i * 3 + 1] << 8) | rgb[i * 3];
	return r;
}

// The item alone, with premultiplied alpha, in an image with kMargem of the client around the box. The
// grid paints all the backgrounds and then all the items on top, without clipping: in the client the items come in
// RenderInterface3D, after RenderEquipmentBox / RenderItemsBoxes, with the full-screen viewport
// (SetViewport(0, 0, WindowWidth, WindowHeight)) and without glScissor. The alpha comes from two draws, over
// black and over white: the opaque gives the same in both; the additive glow becomes its own color as alpha.
HBITMAP DesenhaItem(Contexto& c, const Chave& k, bool& falhou)
{
	falhou = false;
	int bw, bh;
	if (k.lugar >= 0)
		bw = kLugares[k.lugar].w, bh = kLugares[k.lugar].h;
	else
		bw = k.celulasW * 20, bh = k.celulasH * 20;
	const int M = kMargem;
	const double K = k.u / 20.0 * kSS;
	const int pw = (int)lround((bw + 2 * M) * K), ph = (int)lround((bh + 2 * M) * K);
	if (pw <= 0 || ph <= 0 || !GaranteContexto(c, pw, ph))
	{
		falhou = true;
		return nullptr;
	}
	const int level = (k.nivel & 15) << 3;
	float fx, fy;
	int itemLevel;
	const int Type = PontoDaCaixa(k.tipo, level, fx, fy, itemLevel);
	if (Type < 0)
	{
		falhou = true;
		return nullptr;
	}
	float ang[3], bodyHeight, scale;
	int tEsq, tMod;
	PoseDoItem(Type, itemLevel, ang, bodyHeight, scale, tEsq, tMod);
	if (Type >= 0x190 && Type < 0x250 && !(Type == 0x217 || Type == 0x21F) && !IsBowModel3D(Type) && !(Type >= 0x218 && Type < 0x230))
		ang[2] = DuasMaos(Type - modelo::kModelItem) ? 25.f : 15.f;
	if (itemLevel < 0)
		itemLevel = 0;
	const Bmd* esq = Modelo(c, tEsq);
	const Bmd* mod = Modelo(c, tMod);
	if (!esq || !mod)
	{
		falhou = true;
		return nullptr;
	}
	const int fw = (int)lround((bw + 2 * M) * k.u / 20.0), fh = (int)lround((bh + 2 * M) * k.u / 20.0);
	std::vector<uint8_t> preto, branco;
	for (int passada = 0; passada < 2; ++passada)
	{
		glViewport(0, 0, pw, ph);
		const float f = (float)passada;
		glClearColor(f, f, f, 1);
		glClearDepth(1.0);
		// glClear respects the mask: the previous additive pass leaves glDepthMask(GL_FALSE), and without
		// turning depth back on the old depth stays and hides triangles of the next item.
		glDepthMask(GL_TRUE);
		glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
		glDisable(GL_BLEND);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glAlphaFunc(GL_GREATER, 0.25f);
		glFrontFace(GL_CCW);
		glCullFace(GL_BACK);
		// Perspective of the virtual screen (640x480 in K) with the box at the center; the frustum covers box and margin.
		const double W = 640 * K, H = 480 * K, aspect = W / H;
		const double tanv = tan(1.0 * 0.5 * 3.141592 / 180.0);
		const double topo = 20.0 * tanv, dir = topo * aspect;
		const double bx = 320 - bw / 2.0, by = 240 - bh / 2.0;
		const double px0 = (bx - M) * K, px1 = (bx + bw + M) * K, py0 = (by - M) * K, py1 = (by + bh + M) * K;
		glMatrixMode(GL_PROJECTION);
		glLoadIdentity();
		glFrustum(-dir + 2 * dir * px0 / W, -dir + 2 * dir * px1 / W, topo - 2 * topo * py1 / H, topo - 2 * topo * py0 / H, 20.0, 2000.0);
		glMatrixMode(GL_MODELVIEW);
		glLoadIdentity();
		glEnable(GL_DEPTH_TEST);
		glDepthFunc(GL_LEQUAL);
		glDepthMask(GL_TRUE);
		// CreateScreenVector (identity camera) and the 0.1 VectorMA (RenderItem3D).
		const int ix = (int)(bx + bw * fx), iy = (int)(by + bh * fy);
		const double sx = (double)((unsigned)(W * ix) / 640) - W / 2, sy = (double)((unsigned)(H * iy) / 480) - H / 2;
		const double PX = tanv / (W / 2) * aspect, PY = tanv / (H / 2);
		const float pos[3] = { (float)(sx * PX * 2000.0 * 0.1), (float)(-sy * PY * 2000.0 * 0.1), (float)(-2000.0 * 0.1) };
		std::vector<std::array<float, 12>> ossos;
		Animacao(*esq, ang, bodyHeight, ossos);
		Inst in;
		in.c = &c;
		in.b = mod;
		in.indice = tMod;
		Transforma(in, ossos, scale, pos);
		Obj o;
		o.type = Type;
		ItemObjectAttribute(o);
		const float luz[3] = { 1, 1, 1 };
		NivelExcellent(in, o, tMod, luz, o.alpha, itemLevel, k.exc ? 0x3F : 0, RENDER_TEXTURE);
		glFinish();
		LeQuadro(c, pw, ph, fw, fh, passada == 0 ? preto : branco);
	}
	uint32_t* o = nullptr;
	HBITMAP r = NovoDib(fw, fh, o);
	if (!r)
		return nullptr;
	for (size_t i = 0; i < (size_t)fw * fh; ++i)
	{
		int a = 0;
		for (int k2 = 0; k2 < 3; ++k2)
			a = std::max(a, 255 - ((int)branco[i * 3 + k2] - (int)preto[i * 3 + k2]));
		a = std::max(0, std::min(255, a));
		const uint32_t c0 = (uint32_t)std::min<int>(preto[i * 3 + 0], a);
		const uint32_t c1 = (uint32_t)std::min<int>(preto[i * 3 + 1], a);
		const uint32_t c2 = (uint32_t)std::min<int>(preto[i * 3 + 2], a);
		o[i] = ((uint32_t)a << 24) | (c2 << 16) | (c1 << 8) | c0;
	}
	return r;
}

HBITMAP Desenha(Contexto& c, const Chave& k, bool& falhou)
{
	falhou = false;
	if (k.tipo < 0)
	{
		HBITMAP b = DesenhaFundo(c, k);
		falhou = !b;
		return b;
	}
	return DesenhaItem(c, k, falhou);
}

} // namespace

// The client's TwoHand comes from the item's width (>= 2) in the item table; the editor reports it.
namespace {
std::set<int> g_duasMaos;
std::mutex g_mxDuas;
}

void DefineDuasMaos(const std::set<int>& tipos)
{
	std::lock_guard<std::mutex> l(g_mxDuas);
	g_duasMaos = tipos;
}

namespace {

bool DuasMaos(int Type)
{
	std::lock_guard<std::mutex> l(g_mxDuas);
	return g_duasMaos.count(Type) != 0;
}

void Trabalha()
{
	Contexto c;
	c.dataDir = g_data;
	for (;;)
	{
		Chave k;
		{
			std::unique_lock<std::mutex> l(g_mx);
			g_cv.wait(l, [] { return g_sair || !g_fila.empty(); });
			if (g_sair)
				break;
			k = g_fila.front();
			g_fila.pop_front();
		}
		const auto t0 = std::chrono::steady_clock::now();
		bool falhou = false;
		HBITMAP b = Desenha(c, k, falhou);
		const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
		std::vector<HWND> avisar;
		{
			std::lock_guard<std::mutex> l(g_mx);
			Entrada& e = g_cache[k];
			e.bmp = b;
			e.pronto = true;
			e.falhou = falhou || !b;
			e.naFila = false;
			if (e.falhou && k.tipo >= 0)
				g_tiposFalhos.insert(k.tipo);
			avisar.swap(e.avisar);
			g_msTotal += ms;
			++g_desenhadas;
		}
		for (HWND h : avisar)
			if (IsWindow(h))
				PostMessageW(h, WM_RENDER_PRONTO, 0, 0);
	}
	if (c.rc)
	{
		wglMakeCurrent(nullptr, nullptr);
		wglDeleteContext(c.rc);
	}
	if (c.dc)
	{
		SelectObject(c.dc, c.dibOld);
		DeleteDC(c.dc);
	}
	if (c.dib)
		DeleteObject(c.dib);
}

} // namespace

bool Inicia(const std::wstring& pastaData, std::wstring& erro)
{
	Finaliza();
	const DWORD a = GetFileAttributesW((pastaData + L"\\Item").c_str());
	const DWORD p = GetFileAttributesW((pastaData + L"\\Player\\Player.bmd").c_str());
	if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY) || p == INVALID_FILE_ATTRIBUTES)
	{
		erro = pastaData + ZuiTr(L": no Item\\ or Player\\Player.bmd", L": sem Item\\ ou Player\\Player.bmd", L": sin Item\\ ni Player\\Player.bmd", L": thiếu Item\\ hoặc Player\\Player.bmd");
		return false;
	}
	g_data = pastaData;
	g_sair = false;
	g_ativo = true;
	g_thread = std::thread(Trabalha);
	return true;
}

void Finaliza()
{
	if (g_thread.joinable())
	{
		{
			std::lock_guard<std::mutex> l(g_mx);
			g_sair = true;
		}
		g_cv.notify_all();
		g_thread.join();
	}
	g_ativo = false;
	Limpa();
}

bool Ativo() { return g_ativo; }
const std::wstring& PastaData() { return g_data; }

void Limpa()
{
	std::lock_guard<std::mutex> l(g_mx);
	for (auto& e : g_cache)
		if (e.second.bmp)
			DeleteObject(e.second.bmp);
	g_cache.clear();
	g_fila.clear();
	g_tiposFalhos.clear();
}

HBITMAP Pega(const Chave& k, HWND avisar, bool* falhou)
{
	if (falhou)
		*falhou = false;
	if (!g_ativo)
	{
		if (falhou)
			*falhou = true;
		return nullptr;
	}
	std::lock_guard<std::mutex> l(g_mx);
	if (k.tipo >= 0 && g_tiposFalhos.count(k.tipo))
	{
		if (falhou)
			*falhou = true;
		return nullptr;
	}
	Entrada& e = g_cache[k];
	e.uso = ++g_relogio;
	if (e.pronto)
	{
		if (falhou)
			*falhou = e.falhou;
		return e.bmp;
	}
	if (avisar && std::find(e.avisar.begin(), e.avisar.end(), avisar) == e.avisar.end())
		e.avisar.push_back(avisar);
	if (!e.naFila)
	{
		e.naFila = true;
		g_fila.push_back(k);
		g_cv.notify_one();
	}
	// Cache full: drops the finished images used longest ago.
	if (g_cache.size() > kMaxCache)
	{
		std::vector<std::pair<unsigned long long, Chave>> velhos;
		for (auto& p : g_cache)
			if (p.second.pronto)
				velhos.push_back({ p.second.uso, p.first });
		std::sort(velhos.begin(), velhos.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
		for (size_t i = 0; i < velhos.size() / 4; ++i)
		{
			auto it = g_cache.find(velhos[i].second);
			if (it != g_cache.end())
			{
				if (it->second.bmp)
					DeleteObject(it->second.bmp);
				g_cache.erase(it);
			}
		}
	}
	return nullptr;
}

SIZE TamanhoLugar(int lugar, int u)
{
	SIZE s = { 0, 0 };
	if (lugar < 0 || lugar >= 12)
		return s;
	s.cx = (LONG)lround(kLugares[lugar].w * u / 20.0);
	s.cy = (LONG)lround(kLugares[lugar].h * u / 20.0);
	return s;
}

RECT RetanguloItem(const Chave& k, const RECT& caixa)
{
	RECT r = caixa;
	// RenderEqiupment3D (ZzzInventory.cpp): the armor goes in the box (75, 89 - 10), 10 above the slot's
	// background (RenderEquipmentBox paints it at 89); the other slots use their own background's box.
	if (k.lugar == 3)
		OffsetRect(&r, 0, -(int)lround(10 * k.u / 20.0));
	const int m = (int)lround(kMargem * k.u / 20.0);
	InflateRect(&r, m, m);
	return r;
}

POINT PosicaoLugar(int lugar, int u)
{
	POINT p = { 0, 0 };
	if (lugar < 0 || lugar >= 12)
		return p;
	p.x = (LONG)lround(kLugares[lugar].x * u / 20.0);
	p.y = (LONG)lround(kLugares[lugar].y * u / 20.0);
	return p;
}

std::vector<std::wstring> Mensagens()
{
	std::lock_guard<std::mutex> l(g_mx);
	std::vector<std::wstring> v;
	v.swap(g_msgs);
	return v;
}

void Estatisticas(int& imagens, double& msTotal, int& desenhadas)
{
	std::lock_guard<std::mutex> l(g_mx);
	imagens = (int)g_cache.size();
	msTotal = g_msTotal;
	desenhadas = g_desenhadas;
}

} // namespace render
