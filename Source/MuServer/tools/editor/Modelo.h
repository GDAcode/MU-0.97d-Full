// Modelo.h: reading of the models (.bmd) and textures (.OZJ / .OZT) of the 0.97d client, and the
// map from item type -> model file. Port of the client's reconstructed source
// (_publico_97d/Source/Client/Main/src); the origin of each part is in Modelo.cpp.
// CPU only: can be used from any thread (OpenGL stays in Render.cpp).

#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace modelo {

typedef float vec3[3];
typedef float vec4[4];

// Structures as in the client's ZzzBMD.h (only what the inventory drawing uses).
struct Vertice { short no; float pos[3]; };
struct Normal { short no; float normal[3]; short bindVertex; };
struct TexCoord { float u, v; };
struct Triangulo { char poligono; short vertice[4]; short normal[4]; short tex[4]; };

struct Malha
{
	std::vector<Vertice> vertices;
	std::vector<Normal> normais;
	std::vector<TexCoord> texCoords;
	std::vector<Triangulo> triangulos;
	short textura = 0;
	std::string arquivoTextura;		// the name that comes in the .bmd ("Sword01.jpg")
	bool noneBlendMesh = false;
	// TextureScript ("_RHSN" suffix of the texture name): bright, hidden, stream, noneblend.
	bool script = false, sBright = false, sHidden = false, sStream = false, sNoneBlend = false;
};

struct Osso
{
	bool dummy = true;
	short pai = -1;
	// Only pose 0 of action 0 (the inventory draws frame 0 of action 0, RenderItem3D).
	float posicao[3] = { 0, 0, 0 };
	float rotacao[3] = { 0, 0, 0 };
};

struct Bmd
{
	std::string nome;
	int versao = 0;
	std::vector<Malha> malhas;
	std::vector<Osso> ossos;
	int numAcoes = 0;
	bool acao0LockPositions = false;
	float acao0Pos0[3] = { 0, 0, 0 };
};

// Reads the .bmd (BMD::Open2, ZzzBMD.cpp). false: did not open or unexpected format.
bool CarregaBmd(const std::wstring& caminho, Bmd& b, std::string& erro);

// Texture already decoded as the client hands it to OpenGL: sides rounded to a power of 2
// (up to 256), the image in the top-left corner, the rest black.
struct Textura
{
	int largura = 0, altura = 0;	// power of 2
	int componentes = 0;			// 3 (OZJ) or 4 (OZT)
	std::vector<uint8_t> rgba;		// always 4 bytes per pixel (alpha 255 in OZJ)
};

// LoadTextureJpg / LoadTextureTga (ZzzTexture.cpp). nome: the .bmd's or "Effect\\Chrome01.jpg";
// the extension decides (".t..." = OZT, the rest OZJ), as in OpenModelTextures.
bool CarregaTextura(const std::wstring& pastaData, const std::string& relativo, Textura& t);

// The file of the model at index Models[indice] (OpenItemModels / OpenPlayerModels, ZzzOpenData.cpp),
// relative to the Data folder ("Item\\Sword01.bmd"). Empty: the client loads no model there.
std::string ArquivoModelo(int indice);
// The folder of the model's textures ("Item\\" or "Player\\"), as in OpenItemTextures / OpenPlayerTextures.
std::string PastaTexturas(int indice);

constexpr int kModelItem = 400;		// MODEL_ITEM (_define.h)
constexpr int kModelPlayer = 390;	// MODEL_PLAYER (_define.h)

} // namespace modelo
