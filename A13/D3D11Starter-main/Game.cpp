#include "Game.h"
#include "Graphics.h"
#include "Vertex.h"
#include "Input.h"
#include "PathHelpers.h"
#include "Window.h"
#include "BufferStruct.h"
#include "Camera.h"
#include <DirectXMath.h>
#include <WICTextureLoader.h>


// Needed for a helper function to load pre-compiled shader files
#pragma comment(lib, "d3dcompiler.lib")
#include <d3dcompiler.h>

// For the DirectX Math library
using namespace DirectX;

// --------------------------------------------------------
// The constructor is called after the window and graphics API
// are initialized but before the game loop begins
// --------------------------------------------------------
Game::Game()
{
	number = 0;
	ptr = &number;
	localArray[0] = { 0.5f };
	localArray[1] = { 0.5f };
	arrayAsPointer = new float[3];
	vectorStruct = DirectX::XMFLOAT4(10.0f, -2.0f, 99.0f, 0.1f);
	colorTintTriangle = DirectX::XMFLOAT4(1.0f, 0.5f, 0.5f, 1.0f);
	offsetTriangle = XMFLOAT3(0.25, 0, 0);
	colorTintQuad = DirectX::XMFLOAT4(1.0f, 0.5f, 0.5f, 1.0f);
	offsetQuad = XMFLOAT3(0.25, 0, 0);
	colorTintSpaceship = DirectX::XMFLOAT4(1.0f, 0.5f, 0.5f, 1.0f);
	offsetSpaceship = XMFLOAT3(0.25, 0, 0);
	skyColor = XMFLOAT4(0.4f, 0.6f, 0.75f, 1.0f);
	showDemo = false;
	testToggle = false;
	strcpy_s(testText, "Hello ImGui!");
	selectedOption = 0;

	enableBlur = true;

	//lights
	ambientColor = DirectX::XMFLOAT3(0.1f, 0.1f, 0.1f);
		
	Light light1{};
		light1.Type = LIGHT_TYPE_DIRECTIONAL;
		light1.Direction = XMFLOAT3(0.0f, -0.5f, 0.0f);
		light1.Color = XMFLOAT3(0.1f, 0.1f, 1.0f);
		light1.Intensity = 1.0f;

		lights.push_back(light1);
		
	Light light2{};
		light2.Type = LIGHT_TYPE_DIRECTIONAL;
		light2.Direction = XMFLOAT3(0.3f, -0.3f, -0.5f);
		light2.Color = XMFLOAT3(0.2f, 1.0f, 0.1f);
		light2.Intensity = 1.0f;
		lights.push_back(light2);

	Light light3{};
		light3.Type = LIGHT_TYPE_DIRECTIONAL;
		light3.Direction = XMFLOAT3(0.3f, 0.3f, 0.3f);
		light3.Color = XMFLOAT3(1.0f, 0.2f, 0.2f);
		light3.Intensity = 1.0f;
		lights.push_back(light3);

		// Point Light 1 - White
	Light light4{};
		light4.Type = LIGHT_TYPE_POINT;
		light4.Position = XMFLOAT3(-3.0f, 2.0f, -2.0f);
		light4.Color = XMFLOAT3(1.0f, 1.0f, 1.0f);
		light4.Intensity = 1.0f;
		light4.Range = 10.0f;
		lights.push_back(light4);

		
		// Spotlight
	Light light5{};
		light5.Type = LIGHT_TYPE_SPOT;
		light5.Position = XMFLOAT3(0.0f, 5.0f, -2.0f);
		light5.Direction = XMFLOAT3(0.0f, -1.0f, 0.0f);
		light5.Color = XMFLOAT3(1.0f, 1.0f, 1.0f);
		light5.Intensity = 3.0f;
		light5.Range = 10.0f;
		light5.SpotInnerAngle = XMConvertToRadians(20.0f);
		light5.SpotOuterAngle = XMConvertToRadians(35.0f);
		lights.push_back(light5);

	Light light6{};
		light6.Type = LIGHT_TYPE_POINT;
		light6.Position = XMFLOAT3(3.0f, 1.0f, 1.0f);
		light6.Color = XMFLOAT3(0.4f, 0.2f, 0.6f);
		light6.Intensity = 1.0f;
		light6.Range = 10.0f;
		lights.push_back(light6);

		
	// Helper methods for loading shaders, creating some basic
	// geometry to draw and some simple camera matrices.
	//  - You'll be expanding and/or replacing these later
	LoadShaders();
	CreateGeometry();
	activeCameraIndex = 0;

	cameras.push_back(std::make_shared<Camera>(
		Window::AspectRatio(),
		XMFLOAT3(0.0f, 0.0f, -5.0f),
		XM_PI/4
	));

	cameras.push_back(std::make_shared<Camera>(
		Window::AspectRatio(),
		XMFLOAT3(0.0f, 2.0f, -8.0f),
		XM_PI/3
	));

	cameras.push_back(std::make_shared<Camera>(
		Window::AspectRatio(),
		XMFLOAT3(3.0f, 1.0f, -6.0f),
		XM_PI / 2
	));
	// Initialize ImGui itself & platform/renderer backends
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui_ImplWin32_Init(Window::Handle());
	ImGui_ImplDX11_Init(Graphics::Device.Get(), Graphics::Context.Get());
	// Pick a style (uncomment one of these 3)
	ImGui::StyleColorsDark();
	//ImGui::StyleColorsLight();
	//ImGui::StyleColorsClassic();

	




	// Set initial graphics API state
	//  - These settings persist until we change them
	//  - Some of these, like the primitive topology & input layout, probably won't change
	//  - Others, like setting shaders, will need to be moved elsewhere later
	{
		// Tell the input assembler (IA) stage of the pipeline what kind of
		// geometric primitives (points, lines or triangles) we want to draw.  
		// Essentially: "What kind of shape should the GPU draw with our vertices?"
		Graphics::Context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		// Ensure the pipeline knows how to interpret all the numbers stored in
		// the vertex buffer. For this course, all of your vertices will probably
		// have the same layout, so we can just set this once at startup.
		Graphics::Context->IASetInputLayout(inputLayout.Get());

		// Set the active vertex and pixel shaders
		//  - Once you start applying different shaders to different objects,
		//    these calls will need to happen multiple times per frame
		Graphics::Context->VSSetShader(vertexShader.Get(), 0, 0);
	}

	// Set up my constant buffer
	{

		// Set up the shared constant buffer ring
		{
			// Get the Direct3D 11.1 context

			D3D11_BUFFER_DESC cbDesc = {};

			cbDesc.Usage = D3D11_USAGE_DYNAMIC;
			cbDesc.ByteWidth = CONSTANT_BUFFER_RING_SIZE;
			cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
			cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
			cbDesc.MiscFlags = 0;
			cbDesc.StructureByteStride = 0;

			Graphics::Device->CreateBuffer(
				&cbDesc,
				nullptr,
				constantBufferRing.GetAddressOf());

			constantBufferOffset = 0;
			firstConstantBufferAllocation = true;
		}
	}

	CreateShadowMap();
	CreatePostProcessResources();

}


// --------------------------------------------------------
// Clean up memory or objects created by this class
// 
// Note: Using smart pointers means there probably won't
//       be much to manually clean up here!
// --------------------------------------------------------
Game::~Game()
{
	delete[] arrayAsPointer;
	// ImGui clean up
	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
}


// --------------------------------------------------------
// Loads shaders from compiled shader object (.cso) files
// and also created the Input Layout that describes our 
// vertex data to the rendering pipeline. 
// - Input Layout creation is done here because it must 
//    be verified against vertex shader byte code
// - We'll have that byte code already loaded below
// --------------------------------------------------------
void Game::LoadShaders()
{
	// BLOBs (or Binary Large OBjects) for reading raw data from external files
	// - This is a simplified way of handling big chunks of external data
	// - Literally just a big array of bytes read from a file
	ID3DBlob* vertexShaderBlob;

	// Loading shaders
	Microsoft::WRL::ComPtr<ID3D11PixelShader> basicPixelShader = LoadPixelShader(FixPath(L"PixelShader.cso").c_str());
	Microsoft::WRL::ComPtr<ID3D11PixelShader> customPixelShader = LoadPixelShader(FixPath(L"CustomPS.cso").c_str());
	Microsoft::WRL::ComPtr<ID3D11PixelShader> normalPixelShader = LoadPixelShader(FixPath(L"DebugNormalsPS.cso").c_str());
	Microsoft::WRL::ComPtr<ID3D11PixelShader> uvPixelShader = LoadPixelShader(FixPath(L"DebugUVsPS.cso").c_str());
	Microsoft::WRL::ComPtr<ID3D11PixelShader> blendPixelShader = LoadPixelShader(FixPath(L"TextureBlendPS.cso").c_str());
	Microsoft::WRL::ComPtr<ID3D11VertexShader> skyVertexShader = LoadVertexShader(FixPath(L"SkyVertexShader.cso").c_str());
	Microsoft::WRL::ComPtr<ID3D11PixelShader> skyPixelShader = LoadPixelShader(FixPath(L"SkyPixelShader.cso").c_str());
	shadowVertexShader = LoadVertexShader(FixPath(L"ShadowVertexShader.cso").c_str());
	fullscreenVS = LoadVertexShader(FixPath(L"FullscreenVertexShader.cso").c_str());
	blurPS = LoadPixelShader(FixPath(L"BlurPixelShader.cso").c_str());

	// Loading textures
	DirectX::CreateWICTextureFromFile(
		Graphics::Device.Get(),
		Graphics::Context.Get(),
		FixPath(L"../../Textures/floor_albedo.png").c_str(),
		nullptr,
		floorTexture.GetAddressOf()
	);

	DirectX::CreateWICTextureFromFile(
		Graphics::Device.Get(),
		Graphics::Context.Get(),
		FixPath(L"../../Textures/floor_normal.png").c_str(),
		nullptr,
		floorNormal.GetAddressOf()
	);


	DirectX::CreateWICTextureFromFile(
		Graphics::Device.Get(),
		Graphics::Context.Get(),
		FixPath(L"../../Textures/floor_roughness.png").c_str(),
		nullptr,
		floorRoughness.GetAddressOf()
	);

	DirectX::CreateWICTextureFromFile(
		Graphics::Device.Get(),
		Graphics::Context.Get(),
		FixPath(L"../../Textures/floor_metal.png").c_str(),
		nullptr,
		floorMetalness.GetAddressOf()
	);

	DirectX::CreateWICTextureFromFile(
		Graphics::Device.Get(),
		Graphics::Context.Get(),
		FixPath(L"../../Textures/cobblestone.png").c_str(),
		nullptr,
		brickTexture.GetAddressOf()
	);

	DirectX::CreateWICTextureFromFile(
		Graphics::Device.Get(),
		Graphics::Context.Get(),
		FixPath(L"../../Textures/cobblestone_roughness.png").c_str(),
		nullptr,
		brickRoughness.GetAddressOf()
	);

	DirectX::CreateWICTextureFromFile(
		Graphics::Device.Get(),
		Graphics::Context.Get(),
		FixPath(L"../../Textures/cobblestone_metal.png").c_str(),
		nullptr,
		brickMetalness.GetAddressOf()
	);

	DirectX::CreateWICTextureFromFile(
		Graphics::Device.Get(),
		Graphics::Context.Get(),
		FixPath(L"../../Textures/cobblestone_normals.png").c_str(),
		nullptr,
		brickNormal.GetAddressOf()
	);

	DirectX::CreateWICTextureFromFile(
		Graphics::Device.Get(),
		Graphics::Context.Get(),
		FixPath(L"../../Textures/Decal.png").c_str(),
		nullptr,
		decalTexture.GetAddressOf()
	);

	DirectX::CreateWICTextureFromFile(
		Graphics::Device.Get(),
		Graphics::Context.Get(),
		FixPath(L"../../Textures/DecalNormal.png").c_str(),
		nullptr,
		decalNormal.GetAddressOf()
	);

	DirectX::CreateWICTextureFromFile(
		Graphics::Device.Get(),
		Graphics::Context.Get(),
		FixPath(L"../../Textures/Wood.png").c_str(),
		nullptr,
		woodTexture.GetAddressOf()
	);

	DirectX::CreateWICTextureFromFile(
		Graphics::Device.Get(),
		Graphics::Context.Get(),
		FixPath(L"../../Textures/WoodNormal.png").c_str(),
		nullptr,
		woodNormal.GetAddressOf()
	);

	


	D3D11_SAMPLER_DESC samplerDesc = {};

	samplerDesc.Filter = D3D11_FILTER_ANISOTROPIC;

	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;

	samplerDesc.MaxAnisotropy = 16;
	samplerDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;

	samplerDesc.MinLOD = 0.0f;
	samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

	Graphics::Device->CreateSamplerState(
		&samplerDesc,
		textureSampler.GetAddressOf()
	);

	sky = std::make_shared<Sky>(
		std::make_shared<Mesh>("Cube",
			FixPath("../../Assets/Meshes/cube.obj").c_str()),
		textureSampler,
		FixPath(L"../../Planet/right.png").c_str(),
		FixPath(L"../../Planet/left.png").c_str(),
		FixPath(L"../../Planet/up.png").c_str(),
		FixPath(L"../../Planet/down.png").c_str(),
		FixPath(L"../../Planet/front.png").c_str(),
		FixPath(L"../../Planet/back.png").c_str(),
		skyVertexShader,
		skyPixelShader
	);

	//  - Visual Studio will compile our shaders at build time
	//  - They are saved as .cso (Compiled Shader Object) files
	//  - We need to load them when the application starts
	{
		// Read our compiled shader code files into blobs
		// - Essentially just "open the file and plop its contents here"
		// - Uses the custom FixPath() helper from Helpers.h to ensure relative paths
		// - Note the "L" before the string - this tells the compiler the string uses wide characters
		

		D3DReadFileToBlob(FixPath(L"VertexShader.cso").c_str(), &vertexShaderBlob);

		// Create the actual Direct3D shaders on the GPU

		Graphics::Device->CreateVertexShader(
			vertexShaderBlob->GetBufferPointer(),	// Get a pointer to the blob's contents
			vertexShaderBlob->GetBufferSize(),		// How big is that data?
			0,										// No classes in this shader
			vertexShader.GetAddressOf());			// The address of the ID3D11VertexShader pointer
	}

	// Create an input layout 
	//  - This describes the layout of data sent to a vertex shader
	//  - In other words, it describes how to interpret data (numbers) in a vertex buffer
	//  - Doing this NOW because it requires a vertex shader's byte code to verify against!
	//  - Luckily, we already have that loaded (the vertex shader blob above)
	{
		D3D11_INPUT_ELEMENT_DESC inputElements[4] = {};

		inputElements[0].SemanticName = "POSITION";
		inputElements[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
		inputElements[0].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;

		inputElements[1].SemanticName = "TEXCOORD";
		inputElements[1].Format = DXGI_FORMAT_R32G32_FLOAT;
		inputElements[1].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;

		inputElements[2].SemanticName = "NORMAL";
		inputElements[2].Format = DXGI_FORMAT_R32G32B32_FLOAT;
		inputElements[2].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;

		// Tangent
		inputElements[3].Format = DXGI_FORMAT_R32G32B32_FLOAT;
		inputElements[3].SemanticName = "TANGENT";
		inputElements[3].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;

		// Create the input layout, verifying our description against actual shader code
		Graphics::Device->CreateInputLayout(
			inputElements,
			4,
			vertexShaderBlob->GetBufferPointer(),
			vertexShaderBlob->GetBufferSize(),
			inputLayout.GetAddressOf());			// Address of the resulting ID3D11InputLayout pointer
	}
	materials.push_back(std::make_shared<Material>(
		DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f),
		vertexShader,
		basicPixelShader));

	materials.push_back(std::make_shared<Material>(
		DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f),
		vertexShader,
		basicPixelShader));

	materials.push_back(std::make_shared<Material>(
		DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f),
		vertexShader, 
		blendPixelShader));

	materials.push_back(std::make_shared<Material>(
		DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f),
		vertexShader,
		customPixelShader));

	materials.push_back(std::make_shared<Material>(
		DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f),
		vertexShader,
		basicPixelShader));

	materials[0]->AddTextureSRV(0, floorTexture);
	materials[0]->AddTextureSRV(1, floorNormal);
	materials[0]->AddTextureSRV(2, floorRoughness);
	materials[0]->AddTextureSRV(3, floorMetalness);
	materials[0]->AddSampler(0, textureSampler);

	materials[1]->AddTextureSRV(0, brickTexture);
	materials[1]->AddTextureSRV(1, brickNormal);
	materials[1]->AddTextureSRV(2, brickRoughness);
	materials[1]->AddTextureSRV(3, brickMetalness);
	materials[1]->AddSampler(0, textureSampler);

	materials[2]->AddTextureSRV(0, brickTexture);
	materials[2]->AddTextureSRV(1, decalTexture);
	materials[2]->AddSampler(0, textureSampler);

	materials[4]->AddTextureSRV(0, woodTexture);
	materials[4]->AddTextureSRV(1, woodNormal);
	materials[4]->AddSampler(0, textureSampler);

}


// --------------------------------------------------------
// Creates the geometry we're going to draw
// --------------------------------------------------------
void Game::CreateGeometry()
{
	meshes.push_back(std::make_shared<Mesh>("Cube",
		FixPath("../../Assets/Meshes/cube.obj").c_str()));

	meshes.push_back(std::make_shared<Mesh>("Cylinder",
		FixPath("../../Assets/Meshes/cylinder.obj").c_str()));

	meshes.push_back(std::make_shared<Mesh>("Helix",
		FixPath("../../Assets/Meshes/helix.obj").c_str()));

	meshes.push_back(std::make_shared<Mesh>("Quad",
		FixPath("../../Assets/Meshes/Quad.obj").c_str()));

	meshes.push_back(std::make_shared<Mesh>("Quad Double Sided",
		FixPath("../../Assets/Meshes/quad_double_sided.obj").c_str()));

	meshes.push_back(std::make_shared<Mesh>("Sphere",
		FixPath("../../Assets/Meshes/sphere.obj").c_str()));

	meshes.push_back(std::make_shared<Mesh>("Torus",
		FixPath("../../Assets/Meshes/torus.obj").c_str()));

	
	// Make cube
	std::shared_ptr<GameEntity> cube = std::make_shared<GameEntity>(
		meshes[0], materials[1]);

	cube->GetTransform().SetPosition(
		XMFLOAT3(-10.0f, 0.0f, 0.0f));

	cube->GetTransform().SetScale(
		XMFLOAT3(1.5f, 1.5f, 1.5f));

	entities.push_back(cube);

	// Make sphere
	std::shared_ptr<GameEntity> sphere = std::make_shared<GameEntity>(
		meshes[5], materials[2]);

	sphere->GetTransform().SetPosition(
		XMFLOAT3(0.0f, 1.0f, 0.0f));

	sphere->GetTransform().SetScale(
		XMFLOAT3(1.5f, 1.5f, 1.5f));

	entities.push_back(sphere);

	// Make Cylinder
	std::shared_ptr<GameEntity> cylinder = std::make_shared<GameEntity>(
		meshes[1], materials[1]);

	cylinder->GetTransform().SetPosition(
		XMFLOAT3(10.0f, 0.0f, 0.0f));

	cylinder->GetTransform().SetScale(
		XMFLOAT3(1.0f, 2.0f, 1.0f));

	entities.push_back(cylinder);

	// Make Torrus
	std::shared_ptr<GameEntity> torus = std::make_shared<GameEntity>(
		meshes[6], materials[1]);

	torus->GetTransform().SetPosition(
		XMFLOAT3(0.0f, 2.0f, 3.0f));

	torus->GetTransform().SetScale(
		XMFLOAT3(1.5f, 1.5f, 1.5f));

	entities.push_back(torus);



	std::shared_ptr<GameEntity> floor = std::make_shared<GameEntity>(
		meshes[0], materials[4]);

	floor->GetTransform().SetPosition(
		XMFLOAT3(0.0f, -2.0f, 0.0f));

	floor->GetTransform().SetScale(
		XMFLOAT3(20.0f, 0.2f, 20.0f));

	// Bright tint to make shadows easier to see
	floor->GetMaterial()->SetColorTint(
		XMFLOAT4(0.85f, 0.85f, 0.85f, 1.0f));

	entities.push_back(floor);
}


// --------------------------------------------------------
// Handle resizing to match the new window size
//  - Eventually, we'll want to update our 3D camera
// --------------------------------------------------------
void Game::OnResize()
{
    for (auto& camera : cameras)
    {
        camera->UpdateProjectionMatrix(Window::AspectRatio());
    }
}

// --------------------------------------------------------
// Update your game here - user input, move objects, AI, etc.
// --------------------------------------------------------
void Game::Update(float deltaTime, float totalTime)
{
	UINewFrame(deltaTime);

	cameras[activeCameraIndex]->Update(deltaTime);
	
	// Moving shape around
	float cylinderX = 3.0f + sinf(totalTime) * 2.0f;
	entities[3]->GetTransform().SetPosition(
		XMFLOAT3(cylinderX, 0.0f, 0.0f));
	entities[2]->GetTransform().SetRotation(
		XMFLOAT3(0.0f, totalTime, totalTime * 0.5f));

	ImGui::Begin("Minh - ImGui window");
	// Replace the %f with the next parameter, and format as a float
	ImGui::Text("Framerate: %f fps", ImGui::GetIO().Framerate);

	// Replace each %d with the next parameter, and format as decimal integers
	ImGui::Text("Window Resolution: %dx%d", Window::Width(), Window::Height());

	// Draggable slider from 0-100 which reads and updates the variable number
	if (ImGui::SliderInt("Choose a number", &number, 0, 100)) {
		// run this code to console for debug purpose
		printf("New value: %d\n", number);
	}

	// 4 values vectors
	ImGui::DragFloat4("4-component editor", &vectorStruct.x);

	// Changing the sky color
	ImGui::ColorEdit4("Sky Color", &skyColor.x);

	if (ImGui::CollapsingHeader("Color Tint"))
	{
		// Changing the tint color
		ImGui::ColorEdit4("Triangle Tint Color ", &colorTintTriangle.x);
		ImGui::ColorEdit4("Quad Tint Color ", &colorTintQuad.x);
		ImGui::ColorEdit4("Spaceship Tint Color ", &colorTintSpaceship.x);
	}
	
	if (ImGui::CollapsingHeader("Entities"))
	{
		for (int i = 0; i < entities.size(); i++)
		{
			std::string entityName = "Entity " + std::to_string(i);

			if (ImGui::TreeNode(entityName.c_str()))
			{
				Transform& transform = entities[i]->GetTransform();

				// Position
				XMFLOAT3 position = transform.GetPosition();

				if (ImGui::DragFloat3(
					"Position",
					&position.x,
					0.01f
				))
				{
					transform.SetPosition(position);
				}

				// Rotation
				XMFLOAT3 rotation = transform.GetRotation();

				if (ImGui::DragFloat3(
					"Rotation (Radians)",
					&rotation.x,
					0.01f
				))
				{
					transform.SetRotation(rotation);
				}

				// Scale
				XMFLOAT3 scale = transform.GetScale();

				if (ImGui::DragFloat3(
					"Scale",
					&scale.x,
					0.01f
				))
				{
					transform.SetScale(scale);
				}

				ImGui::TreePop();
			}
		}

	}

	if (ImGui::CollapsingHeader("Materials"))
	{
		for (int i = 0; i < materials.size(); i++)
		{
			auto& material = materials[i];

			ImGui::PushID(i);

			std::string name = "Material " + std::to_string(i);

			if (ImGui::TreeNode(name.c_str()))
			{
				// Edit color tint
				XMFLOAT4 tint = material->GetColorTint();

				if (ImGui::ColorEdit4("Color Tint", &tint.x))
				{
					material->SetColorTint(tint);
				}

				// Edit UV scale
				XMFLOAT2 uvScale = material->GetUVScale();

				if (ImGui::DragFloat2(
					"UV Scale", &uvScale.x, 0.05f))
				{
					material->SetUVScale(uvScale);
				}

				// Edit UV offset
				XMFLOAT2 uvOffset = material->GetUVOffset();

				if (ImGui::DragFloat2(
					"UV Offset", &uvOffset.x, 0.01f))
				{
					material->SetUVOffset(uvOffset);
				}

				// Display all textures used by this material
				ImGui::Text("Textures:");

				for (const auto& entry : material->GetTextureSRVs())
				{
					ImGui::PushID(static_cast<int>(entry.first));

					std::string textureLabel =
						"Texture slot " + std::to_string(entry.first);

					ImGui::Text("%s", textureLabel.c_str());

					ImGui::Image(
						entry.second.Get(),
						ImVec2(96.0f, 96.0f));

					ImGui::PopID();
				}

				ImGui::TreePop();
			}

			ImGui::PopID();
		}

	}

	// Lighting Controls
	if (ImGui::CollapsingHeader("Lighting"))
	{
		// Ambient Lighting
		if (ImGui::TreeNode("Ambient Light"))
		{
			ImGui::ColorEdit3(
				"Ambient Color",
				&ambientColor.x
			);

			ImGui::TreePop();
		}

		ImGui::Separator();

		// Individual Lights
		for (int i = 0; i < lights.size(); i++)
		{
			Light& light = lights[i];

			ImGui::PushID(i);

			std::string lightName =
				"Light " + std::to_string(i + 1);

			if (ImGui::TreeNode(lightName.c_str()))
			{
				// Display light type
				const char* lightType = "Unknown";

				if (light.Type == LIGHT_TYPE_DIRECTIONAL)
					lightType = "Directional";
				else if (light.Type == LIGHT_TYPE_POINT)
					lightType = "Point";
				else if (light.Type == LIGHT_TYPE_SPOT)
					lightType = "Spot";

				ImGui::Text("Type: %s", lightType);

				// Light Color
				ImGui::ColorEdit3(
					"Light Color",
					&light.Color.x
				);

				// Light Intensity
				ImGui::SliderFloat(
					"Intensity",
					&light.Intensity,
					0.0f,
					5.0f
				);

				ImGui::TreePop();
			}

			ImGui::PopID();
		}
	}



	if (ImGui::CollapsingHeader("Meshes")) {
		for (std::shared_ptr<Mesh> mesh : meshes)
		{
			std::string headerName = "Meshes: " + mesh->GetName();
			if (ImGui::TreeNode(headerName.c_str()))
			{
				ImGui::Text("Triangles: %d", mesh->GetIndexCount()/3);
				ImGui::Text("Vertices: %d", mesh->GetVertexCount());
				ImGui::Text("Indices: %d", mesh->GetIndexCount());
				ImGui::TreePop();
			}
		}
	}

	ImGui::Image(
		(ImTextureID)shadowSRV.Get(),
		ImVec2(512, 512));

	if (ImGui::CollapsingHeader("Post Processing"))
	{
		ImGui::Checkbox("Enable Blur", &enableBlur);
	}

	if (ImGui::Button("Show/Hide Demo Window"))
	{
		showDemo = !showDemo;
	}

	

	ImGui::End();
	ImGui::Begin("Camera");

	for (int i = 0; i < cameras.size(); i++)
	{
		char label[32];
		sprintf_s(label, "Camera %d", i + 1);

		if (ImGui::RadioButton(label, activeCameraIndex == i))
		{
			activeCameraIndex = i;
		}
	}

	XMFLOAT3 position =
		cameras[activeCameraIndex]->GetTransform().GetPosition();

	float fov =
		cameras[activeCameraIndex]->GetFieldOfView();

	ImGui::Separator();

	ImGui::Text("Active Camera: %d", activeCameraIndex + 1);

	ImGui::Text(
		"Position: %.2f, %.2f, %.2f",
		position.x,
		position.y,
		position.z
	);

	ImGui::Text(
		"Field of View: %.2f degrees",
		XMConvertToDegrees(fov)
	);

	

	ImGui::End();



	// Example input checking: Quit if the escape key is pressed
	if (Input::KeyDown(VK_ESCAPE))
		Window::Quit();
}

void Game::UINewFrame(float deltaTime)
{
	// Feed fresh data to ImGui
	ImGuiIO& io = ImGui::GetIO();
	io.DeltaTime = deltaTime;
	io.DisplaySize.x = (float)Window::Width();
	io.DisplaySize.y = (float)Window::Height();
	// Reset the frame
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
	// Determine new input capture
	Input::SetKeyboardCapture(io.WantCaptureKeyboard);
	Input::SetMouseCapture(io.WantCaptureMouse);
	// Show the demo window
	if (showDemo)
	{
		ImGui::ShowDemoWindow();
	}
}


// --------------------------------------------------------
// Clear the screen, redraw everything, present to the user
// --------------------------------------------------------
void Game::Draw(float deltaTime, float totalTime)
{
	constantBufferOffset = 0;
	firstConstantBufferAllocation = true;
	// Frame START
	// - These things should happen ONCE PER FRAME
	// - At the beginning of Game::Draw() before drawing *anything*
	{
		// Clear the back buffer (erase what's on screen) and depth buffer
		Graphics::Context->ClearRenderTargetView(Graphics::BackBufferRTV.Get(), &skyColor.x);
		Graphics::Context->ClearDepthStencilView(Graphics::DepthBufferDSV.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
	}

	// Render the shadow map before rendering anything to the screen
	RenderShadowMap();

	// Clear the post-processing render target
	float clearColor[] = { 0.0f, 0.0f, 0.0f, 1.0f };

	Graphics::Context->ClearRenderTargetView(
		ppRTV.Get(),
		clearColor
	);

	// Clear the existing depth buffer
	Graphics::Context->ClearDepthStencilView(
		Graphics::DepthBufferDSV.Get(),
		D3D11_CLEAR_DEPTH,
		1.0f,
		0
	);

	// Render the 3D scene into the offscreen texture
	Graphics::Context->OMSetRenderTargets(
		1,
		ppRTV.GetAddressOf(),
		Graphics::DepthBufferDSV.Get()
	);

	// Set the shadow map and shadow sampler for upcoming draws
	Graphics::Context->PSSetShaderResources(4, 1, shadowSRV.GetAddressOf());
	Graphics::Context->PSSetSamplers(1, 1, shadowSampler.GetAddressOf());


	// Draw every entity
	for (auto& entity : entities)
	{
		std::shared_ptr<Material> material = entity->GetMaterial();

		// Bind the shaders specified by this entity's material
		Graphics::Context->VSSetShader(
			material->GetVertexShader().Get(),
			0,
			0);

		Graphics::Context->PSSetShader(
			material->GetPixelShader().Get(),
			0,
			0);


		// World matrix
		// Update the vertex shader buffer as before
		VertexShaderExternalData vsData{};
		vsData.WorldMatrix = entity->GetTransform().GetWorldMatrix();
		vsData.WorldInvTransMatrix = entity->GetTransform().GetWorldInverseTransposeMatrix();
		vsData.ViewMatrix = cameras[activeCameraIndex]->GetViewMatrix();
		vsData.ProjectionMatrix = cameras[activeCameraIndex]->GetProjectionMatrix();
		vsData.lightViewMatrix = lightViewMatrix;
		vsData.lightProjMatrix = lightProjectionMatrix;

		FillAndBindNextConstantBuffer(
			&vsData,
			sizeof(VertexShaderExternalData),
			D3D11_VERTEX_SHADER,
			0);


		// Update the pixel shader buffer separately
		PixelShaderExternalData psData{};
		memcpy(&psData.lights, &lights[0], sizeof(Light) * lights.size());
		psData.ColorTint = material->GetColorTint();
		psData.Padding = XMFLOAT3(0.0f, 0.0f, 0.0f);
		psData.UVScale = material->GetUVScale();
		psData.UVOffset = material->GetUVOffset();
		psData.cameraPosition = cameras[activeCameraIndex]->GetTransform().GetPosition();
		psData.ambientColor = ambientColor;
		
		FillAndBindNextConstantBuffer(
			&psData,
			sizeof(PixelShaderExternalData),
			D3D11_PIXEL_SHADER,
			0);

		
		entity->GetMaterial()->BindTexturesAndSamplers(
			Graphics::Context.Get());


		// Draw the entity
		entity->Draw();
	}


	// --------------------------------------------
	// Draw Skybox
	// --------------------------------------------

	if (sky)
	{
		SkyVertexShaderData skyData = {};

		// Get camera matrices
		skyData.View = cameras[activeCameraIndex]->GetViewMatrix();

		skyData.Projection =
			cameras[activeCameraIndex]->GetProjectionMatrix();

		// Bind vertex shader constant buffer
		FillAndBindNextConstantBuffer(
			&skyData,
			sizeof(SkyVertexShaderData),
			D3D11_VERTEX_SHADER,
			0
		);

		// Draw skybox
		sky->Draw(cameras[activeCameraIndex]);
	}
	// Switch back to the back buffer
	Graphics::Context->OMSetRenderTargets(
		1,
		Graphics::BackBufferRTV.GetAddressOf(),
		nullptr
	);

	// Activate fullscreen shaders
	Graphics::Context->VSSetShader(fullscreenVS.Get(), nullptr, 0);
	Graphics::Context->PSSetShader(blurPS.Get(), nullptr, 0);

	// Bind the rendered scene texture
	Graphics::Context->PSSetShaderResources(
		0,
		1,
		ppSRV.GetAddressOf()
	);

	// Bind the post-processing sampler
	Graphics::Context->PSSetSamplers(
		0,
		1,
		ppSampler.GetAddressOf()
	);

	// Set up blur data
	struct BlurExternalData
	{
		int blurRadius;
		float pixelWidth;
		float pixelHeight;
		float padding;
	};

	BlurExternalData blurData = {};

	blurData.blurRadius = 2;
	blurData.pixelWidth = 1.0f / Window::Width();
	blurData.pixelHeight = 1.0f / Window::Height();

	FillAndBindNextConstantBuffer(
		&blurData,
		sizeof(BlurExternalData),
		D3D11_PIXEL_SHADER,
		0
	);

	// Draw the fullscreen triangle
	Graphics::Context->Draw(3, 0);

	// Unbind the render target texture from the pixel shader
	ID3D11ShaderResourceView* nullSRV = nullptr;

	Graphics::Context->PSSetShaderResources(
		0,
		1,
		&nullSRV
	);
	if (enableBlur)
	{
		// Activate fullscreen shaders
		Graphics::Context->VSSetShader(fullscreenVS.Get(), nullptr, 0);
		Graphics::Context->PSSetShader(blurPS.Get(), nullptr, 0);

		// Bind the rendered scene texture
		Graphics::Context->PSSetShaderResources(
			0,
			1,
			ppSRV.GetAddressOf()
		);

		// Bind the post-processing sampler
		Graphics::Context->PSSetSamplers(
			0,
			1,
			ppSampler.GetAddressOf()
		);

		// Set up blur data
		struct BlurExternalData
		{
			int blurRadius;
			float pixelWidth;
			float pixelHeight;
			float padding;
		};

		BlurExternalData blurData = {};

		blurData.blurRadius = 2;
		blurData.pixelWidth = 1.0f / Window::Width();
		blurData.pixelHeight = 1.0f / Window::Height();

		FillAndBindNextConstantBuffer(
			&blurData,
			sizeof(BlurExternalData),
			D3D11_PIXEL_SHADER,
			0
		);

		// Draw the fullscreen triangle
		Graphics::Context->Draw(3, 0);

		// Unbind the render target texture
		ID3D11ShaderResourceView* nullSRVs[16] = {};
		Graphics::Context->PSSetShaderResources(0, 16, nullSRVs);
	}
	else
	{
		Microsoft::WRL::ComPtr<ID3D11Resource> backBufferResource;

		Graphics::BackBufferRTV->GetResource(
			backBufferResource.GetAddressOf()
		);

		Microsoft::WRL::ComPtr<ID3D11Resource> sceneResource;

		ppSRV->GetResource(sceneResource.GetAddressOf());

		Graphics::Context->CopyResource(
			backBufferResource.Get(),
			sceneResource.Get()
		);
	}
	ID3D11ShaderResourceView* nullSRVs[16] = {};
	Graphics::Context->PSSetShaderResources(0, 16, nullSRVs);
	// Frame END
	// - These should happen exactly ONCE PER FRAME
	// - At the very end of the frame (after drawing *everything*)
	{
		// Present at the end of the frame
		bool vsync = Graphics::VsyncState();

		// Draw UI
		ImGui::Render(); // Turns this frame’s UI into renderable triangles
		ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData()); // Draws it to the screen

		Graphics::SwapChain->Present(
			vsync ? 1 : 0,
			vsync ? 0 : DXGI_PRESENT_ALLOW_TEARING);

		// Re-bind back buffer and depth buffer after presenting
		Graphics::Context->OMSetRenderTargets(
			1,
			Graphics::BackBufferRTV.GetAddressOf(),
			Graphics::DepthBufferDSV.Get());
	}
}

void Game::UpdateConstantBuffer(
	const VertexShaderExternalData& data)
{
	D3D11_MAPPED_SUBRESOURCE map{};

	Graphics::Context->Map(
		constantBuffer.Get(),
		0,
		D3D11_MAP_WRITE_DISCARD,
		0,
		&map
	);

	memcpy(
		map.pData,
		&data,
		sizeof(VertexShaderExternalData)
	);

	Graphics::Context->Unmap(
		constantBuffer.Get(),
		0
	);
}

Microsoft::WRL::ComPtr<ID3D11PixelShader> Game::LoadPixelShader(const wchar_t* path)
{
	// Read the contents of the compiled shader object to a blob
	ID3DBlob* shaderBlob;
	D3DReadFileToBlob(path, &shaderBlob);

	// Create the pixel shader and return it
	Microsoft::WRL::ComPtr<ID3D11PixelShader> shader;
	Graphics::Device->CreatePixelShader(
		shaderBlob->GetBufferPointer(),	// Pointer to blob's contents
		shaderBlob->GetBufferSize(),	// How big is that data?
		0,								// No classes in this shader
		shader.GetAddressOf());			// Address of the ID3D11PixelShader pointer
	return shader;
}

Microsoft::WRL::ComPtr<ID3D11VertexShader> Game::LoadVertexShader(const wchar_t* path)
{
	ID3DBlob* shaderBlob;
	D3DReadFileToBlob(path, &shaderBlob);

	// Create the pixel shader and return it
	Microsoft::WRL::ComPtr<ID3D11VertexShader> shader;
	Graphics::Device->CreateVertexShader(
		shaderBlob->GetBufferPointer(),	// Pointer to blob's contents
		shaderBlob->GetBufferSize(),	// How big is that data?
		0,								// No classes in this shader
		shader.GetAddressOf());			// Address of the ID3D11PixelShader pointer
	return shader;
}

void Game::CreateShadowMap()
{
	// Create the shadow map texture
	D3D11_TEXTURE2D_DESC shadowTextureDesc = {};

	shadowTextureDesc.Width = shadowMapResolution;
	shadowTextureDesc.Height = shadowMapResolution;
	shadowTextureDesc.MipLevels = 1;
	shadowTextureDesc.ArraySize = 1;

	// Depth texture format
	shadowTextureDesc.Format = DXGI_FORMAT_R32_TYPELESS;

	shadowTextureDesc.SampleDesc.Count = 1;
	shadowTextureDesc.SampleDesc.Quality = 0;

	shadowTextureDesc.Usage = D3D11_USAGE_DEFAULT;

	// Allow it to be used as both depth buffer and texture
	shadowTextureDesc.BindFlags =
		D3D11_BIND_DEPTH_STENCIL |
		D3D11_BIND_SHADER_RESOURCE;

	shadowTextureDesc.CPUAccessFlags = 0;
	shadowTextureDesc.MiscFlags = 0;

	Microsoft::WRL::ComPtr<ID3D11Texture2D> shadowTexture;

	Graphics::Device->CreateTexture2D(
		&shadowTextureDesc,
		0,
		shadowTexture.GetAddressOf());


	// ------------------------------------------
	// Depth Stencil View
	// ------------------------------------------

	D3D11_DEPTH_STENCIL_VIEW_DESC shadowDSVDesc = {};

	shadowDSVDesc.Format = DXGI_FORMAT_D32_FLOAT;
	shadowDSVDesc.ViewDimension =
		D3D11_DSV_DIMENSION_TEXTURE2D;

	shadowDSVDesc.Texture2D.MipSlice = 0;

	Graphics::Device->CreateDepthStencilView(
		shadowTexture.Get(),
		&shadowDSVDesc,
		shadowDSV.GetAddressOf());


	// ------------------------------------------
	// Shader Resource View
	// ------------------------------------------

	D3D11_SHADER_RESOURCE_VIEW_DESC shadowSRVDesc = {};

	shadowSRVDesc.Format = DXGI_FORMAT_R32_FLOAT;

	shadowSRVDesc.ViewDimension =
		D3D11_SRV_DIMENSION_TEXTURE2D;

	shadowSRVDesc.Texture2D.MostDetailedMip = 0;
	shadowSRVDesc.Texture2D.MipLevels = 1;

	Graphics::Device->CreateShaderResourceView(
		shadowTexture.Get(),
		&shadowSRVDesc,
		shadowSRV.GetAddressOf());


	D3D11_SAMPLER_DESC shadowSampDesc = {};
	shadowSampDesc.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_MIP_LINEAR; // COMPARISON filter!
	shadowSampDesc.ComparisonFunc = D3D11_COMPARISON_LESS;
	shadowSampDesc.AddressU = D3D11_TEXTURE_ADDRESS_BORDER;
	shadowSampDesc.AddressV = D3D11_TEXTURE_ADDRESS_BORDER;
	shadowSampDesc.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
	shadowSampDesc.BorderColor[0] = 1.0f;
	shadowSampDesc.BorderColor[1] = 1.0f;
	shadowSampDesc.BorderColor[2] = 1.0f;
	shadowSampDesc.BorderColor[3] = 1.0f;
	Graphics::Device->CreateSamplerState(&shadowSampDesc, shadowSampler.GetAddressOf());

	// Create a rasterizer state
	// so it can be regenerated via UI changes.
	ShadowRasterizerDesc = {};
	ShadowRasterizerDesc.FillMode = D3D11_FILL_SOLID;
	ShadowRasterizerDesc.CullMode = D3D11_CULL_BACK;
	ShadowRasterizerDesc.DepthClipEnable = false;
	ShadowRasterizerDesc.DepthBias = 1000; // Multiplied by (smallest possible positive value storable in the depth buffer)
	ShadowRasterizerDesc.DepthBiasClamp = 0.0f;
	ShadowRasterizerDesc.SlopeScaledDepthBias = 5.0f;
	Graphics::Device->CreateRasterizerState(&ShadowRasterizerDesc, ShadowRasterizerState.GetAddressOf());

	float lightProjectionSize = 30.0f;

	DirectX::XMFLOAT3 shadowLightDirection =
		DirectX::XMFLOAT3(0.0f, -1.0f, 0.0f);

	XMVECTOR lightDir = XMVector3Normalize(
		XMLoadFloat3(&shadowLightDirection));

	// Position the light camera behind the scene
	XMVECTOR lightPosition = -lightDir * 20.0f;

	// Avoid a parallel direction/up vector
	XMVECTOR worldUp = XMVectorSet(0, 1, 0, 0);

	if (abs(XMVectorGetY(lightDir)) > 0.99f)
	{
		worldUp = XMVectorSet(0, 0, 1, 0);
	}

	// Light's view matrix
	XMMATRIX lightView = XMMatrixLookToLH(
		lightPosition,
		lightDir,
		worldUp);

	// Light's orthographic projection
	XMMATRIX lightProjection = XMMatrixOrthographicLH(
		lightProjectionSize,
		lightProjectionSize,
		1.0f,
		100.0f);

	// Store matrices for shaders
	XMStoreFloat4x4(&lightViewMatrix, lightView);
	XMStoreFloat4x4(&lightProjectionMatrix, lightProjection);
}

void Game::RenderShadowMap()
{
	// Initial pipeline setup - No RTV necessary - Clear shadow map
	Graphics::Context->OMSetRenderTargets(0, 0, shadowDSV.Get());
	Graphics::Context->ClearDepthStencilView(shadowDSV.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
	Graphics::Context->RSSetState(ShadowRasterizerState.Get());

	// Need to create a viewport that matches the shadow map resolution
	D3D11_VIEWPORT viewport = {};
	viewport.TopLeftX = 0.0f;
	viewport.TopLeftY = 0.0f;
	viewport.Width = (float)shadowMapResolution;
	viewport.Height = (float)shadowMapResolution;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	Graphics::Context->RSSetViewports(1, &viewport);

	// Turn on our shadow map Vertex Shader
	// and turn OFF the pixel shader entirely
	Graphics::Context->VSSetShader(shadowVertexShader.Get(), 0, 0);
	Graphics::Context->PSSetShader(0, 0, 0); // No PS

	struct ShadowVSData
	{
		XMFLOAT4X4 world;
		XMFLOAT4X4 view;
		XMFLOAT4X4 proj;
	};

	ShadowVSData vsData = {};
	vsData.view = lightViewMatrix;
	vsData.proj = lightProjectionMatrix;


	// Loop and draw all entities
	for (auto& e : entities)
	{
		// Update the world matrix and send to GPU
		vsData.world = e->GetTransform().GetWorldMatrix();
		FillAndBindNextConstantBuffer(&vsData, sizeof(ShadowVSData), D3D11_VERTEX_SHADER, 0);

		// Draw the mesh
		e->Draw();
	}


	// After rendering the shadow map, go back to the screen
	Graphics::Context->OMSetRenderTargets(1, Graphics::BackBufferRTV.GetAddressOf(), Graphics::DepthBufferDSV.Get());
	viewport.Width = (float)Window::Width();
	viewport.Height = (float)Window::Height();
	Graphics::Context->RSSetViewports(1, &viewport);
	Graphics::Context->RSSetState(0);
}

void Game::CreatePostProcessResources()
{
	// Describe the texture that will hold the rendered scene
	D3D11_TEXTURE2D_DESC textureDesc = {};

	textureDesc.Width = Window::Width();
	textureDesc.Height = Window::Height();
	textureDesc.MipLevels = 1;
	textureDesc.ArraySize = 1;
	textureDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	textureDesc.SampleDesc.Count = 1;
	textureDesc.SampleDesc.Quality = 0;
	textureDesc.Usage = D3D11_USAGE_DEFAULT;

	textureDesc.BindFlags =
		D3D11_BIND_RENDER_TARGET |
		D3D11_BIND_SHADER_RESOURCE;

	textureDesc.CPUAccessFlags = 0;
	textureDesc.MiscFlags = 0;

	Microsoft::WRL::ComPtr<ID3D11Texture2D> ppTexture;

	Graphics::Device->CreateTexture2D(
		&textureDesc,
		nullptr,
		ppTexture.GetAddressOf()
	);

	// Create Render Target View
	D3D11_RENDER_TARGET_VIEW_DESC rtvDesc = {};
	rtvDesc.Format = textureDesc.Format;
	rtvDesc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
	rtvDesc.Texture2D.MipSlice = 0;

	Graphics::Device->CreateRenderTargetView(
		ppTexture.Get(),
		&rtvDesc,
		ppRTV.GetAddressOf()
	);

	// Create Shader Resource View
	Graphics::Device->CreateShaderResourceView(
		ppTexture.Get(),
		nullptr,
		ppSRV.GetAddressOf()
	);

	// Create post-processing sampler
	D3D11_SAMPLER_DESC samplerDesc = {};

	samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;

	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;

	samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

	Graphics::Device->CreateSamplerState(
		&samplerDesc,
		ppSampler.GetAddressOf()
	);
}

void Game::FillAndBindNextConstantBuffer(const void* data, int dataSize, D3D11_SHADER_TYPE shaderType, int slot)
{
	// Each allocation starts on a 256-byte boundary
	unsigned int allocationSize =
		(dataSize + CONSTANT_BUFFER_ALIGNMENT - 1)
		/ CONSTANT_BUFFER_ALIGNMENT
		* CONSTANT_BUFFER_ALIGNMENT;

	// Map the shared buffer
	D3D11_MAPPED_SUBRESOURCE mapped = {};

	D3D11_MAP mapType = firstConstantBufferAllocation
		? D3D11_MAP_WRITE_DISCARD
		: D3D11_MAP_WRITE_NO_OVERWRITE;

	Graphics::Context->Map(
		constantBufferRing.Get(),
		0,
		mapType,
		0,
		&mapped);



	// Copy data into the next available section
	memcpy(
		static_cast<char*>(mapped.pData) + constantBufferOffset,
		data,
		dataSize);

	Graphics::Context->Unmap(constantBufferRing.Get(), 0);

	// Convert byte offsets and sizes to 16-byte constant units
	unsigned int firstConstant = constantBufferOffset / 16;
	unsigned int numConstants = allocationSize / 16;

	ID3D11Buffer* buffer = constantBufferRing.Get();

	// Bind only the section used by this shader
	if (shaderType == D3D11_VERTEX_SHADER)
	{
		Graphics::Context->VSSetConstantBuffers1(
			slot,
			1,
			&buffer,
			&firstConstant,
			&numConstants);
	}
	else if (shaderType == D3D11_PIXEL_SHADER)
	{
		Graphics::Context->PSSetConstantBuffers1(
			slot,
			1,
			&buffer,
			&firstConstant,
			&numConstants);
	}

	// Advance to the next available section
	constantBufferOffset += allocationSize;
	firstConstantBufferAllocation = false;
}
 
