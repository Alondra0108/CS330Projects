///////////////////////////////////////////////////////////////////////////////
// scenemanager.cpp
// ============
// manage the preparing and rendering of 3D scenes - textures, materials, lighting
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//  Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>

// declaration of global variables
namespace
{
    const char* g_ModelName = "model";
    const char* g_ColorValueName = "objectColor";
    const char* g_TextureValueName = "objectTexture";
    const char* g_UseTextureName = "bUseTexture";
    const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager* pShaderManager)
{
    m_pShaderManager = pShaderManager;
    m_basicMeshes = new ShapeMeshes();

    // initialize texture array to ensure all slots start empty
    m_loadedTextures = 0;
    for (int i = 0; i < 16; ++i)
    {
        m_textureIDs[i].ID = 0;
        m_textureIDs[i].tag = "";
    }
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
    m_pShaderManager = NULL;
    delete m_basicMeshes;
    m_basicMeshes = NULL;
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  This method is used for loading textures from image files,
 *  configuring the texture mapping parameters in OpenGL,
 *  generating the mipmaps, and loading the read texture into
 *  the next available texture slot in memory.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
    int width = 0;
    int height = 0;
    int colorChannels = 0;
    GLuint textureID = 0;

    // indicate to always flip images vertically when loaded
    stbi_set_flip_vertically_on_load(true);

    // try to parse the image data from the specified image file
    unsigned char* image = stbi_load(
        filename,
        &width,
        &height,
        &colorChannels,
        0);

    // if the image was successfully read from the image file
    if (image)
    {
        std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;

        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);

        // set the texture wrapping parameters
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        // set texture filtering parameters
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        // if the loaded image is in RGB format
        if (colorChannels == 3)
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
        // if the loaded image is in RGBA format - it supports transparency
        else if (colorChannels == 4)
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
        else
        {
            std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
            return false;
        }

        // generate the texture mipmaps for mapping textures to lower resolutions
        glGenerateMipmap(GL_TEXTURE_2D);

        // free the image data from local memory
        stbi_image_free(image);
        glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture

        // register the loaded texture and associate it with the special tag string
        m_textureIDs[m_loadedTextures].ID = textureID;
        m_textureIDs[m_loadedTextures].tag = tag;
        m_loadedTextures++;

        return true;
    }

    std::cout << "Could not load image:" << filename << std::endl;

    // Error loading the image
    return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  This method is used for binding the loaded textures to
 *  OpenGL texture memory slots.  There are up to 16 slots.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
    for (int i = 0; i < m_loadedTextures; i++)
    {
        // bind textures on corresponding texture units
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
    }
}

/***********************************************************
 *  DestroyGLTextures()
 *
 *  This method is used for freeing the memory in all the
 *  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
    for (int i = 0; i < m_loadedTextures; i++)
    {
        glGenTextures(1, &m_textureIDs[i].ID);
    }
}

/***********************************************************
 *  FindTextureID()
 *
 *  This method is used for getting an ID for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************
int SceneManager::FindTextureID(std::string tag)
{
    int textureID = -1;
    int index = 0;
    bool bFound = false;

    while ((index < m_loadedTextures) && (bFound == false))
    {
        if (m_textureIDs[index].tag.compare(tag) == 0)
        {
            textureID = m_textureIDs[index].ID;
            bFound = true;
        }
        else
            index++;
    }

    return(textureID);
}

/***********************************************************
 *  FindTextureSlot()
 *
 *  This method is used for getting a slot index for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
    int textureSlot = -1;
    int index = 0;
    bool bFound = false;

    while ((index < m_loadedTextures) && (bFound == false))
    {
        if (m_textureIDs[index].tag.compare(tag) == 0)
        {
            textureSlot = index;
            bFound = true;
        }
        else
            index++;
    }

    return(textureSlot);
}

/***********************************************************
 *  FindMaterial()
 *
 *  This method is used for getting a material from the previously
 *  defined materials list that is associated with the passed in tag.
 ***********************************************************/
//***********************************************************
//  FindMaterial()
//
//  This method is used for getting a material from the previously
//  defined materials list that is associated with the passed in tag.
//***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
    if (m_objectMaterials.size() == 0)
    {
        return(false);
    }

    int index = 0;
    bool bFound = false;
    while ((index < m_objectMaterials.size()) && (bFound == false))
    {
        if (m_objectMaterials[index].tag.compare(tag) == 0)
        {
            bFound = true;
            material.diffuseColor = m_objectMaterials[index].diffuseColor;
            material.specularColor = m_objectMaterials[index].specularColor;
            material.shininess = m_objectMaterials[index].shininess;
            // preserve ambient values as well
            material.ambientColor = m_objectMaterials[index].ambientColor;
            material.ambientStrength = m_objectMaterials[index].ambientStrength;
        }
        else
        {
            index++;
        }
    }

    return(true);
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
    glm::vec3 scaleXYZ,
    float XrotationDegrees,
    float YrotationDegrees,
    float ZrotationDegrees,
    glm::vec3 positionXYZ)
{
    // variables for this method
    glm::mat4 modelView;
    glm::mat4 scale;
    glm::mat4 rotationX;
    glm::mat4 rotationY;
    glm::mat4 rotationZ;
    glm::mat4 translation;

    // set the scale value in the transform buffer
    scale = glm::scale(scaleXYZ);
    // set the rotation values in the transform buffer
    rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
    rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
    rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
    // set the translation value in the transform buffer
    translation = glm::translate(positionXYZ);

    modelView = translation * rotationZ * rotationY * rotationX * scale;

    if (NULL != m_pShaderManager)
    {
        m_pShaderManager->setMat4Value(g_ModelName, modelView);
    }
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
    float redColorValue,
    float greenColorValue,
    float blueColorValue,
    float alphaValue)
{
    // variables for this method
    glm::vec4 currentColor;

    currentColor.r = redColorValue;
    currentColor.g = greenColorValue;
    currentColor.b = blueColorValue;
    currentColor.a = alphaValue;

    if (NULL != m_pShaderManager)
    {
        m_pShaderManager->setIntValue(g_UseTextureName, false);
        m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
    }
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(
    std::string textureTag)
{
    if (NULL != m_pShaderManager)
    {
        m_pShaderManager->setIntValue(g_UseTextureName, true);

        int textureID = -1;
        textureID = FindTextureSlot(textureTag);
        m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
    }
}

/***********************************************************
 *  SetTextureUVScale()
 *
 *  This method is used for setting the texture UV scale
 *  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
    if (NULL != m_pShaderManager)
    {
        m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
    }
}

/***********************************************************
 *  SetShaderMaterial()
 *
 *  This method is used for passing the material values
 *  into the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(
    std::string materialTag)
{
    if (m_objectMaterials.size() > 0)
    {
        OBJECT_MATERIAL material;
        bool bReturn = false;

        bReturn = FindMaterial(materialTag, material);
        if (bReturn == true)
        {
            m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
            m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
            m_pShaderManager->setFloatValue("material.shininess", material.shininess);
            m_pShaderManager->setVec3Value("material.ambientColor", material.ambientColor);
            m_pShaderManager->setFloatValue("material.ambientStrength", material.ambientStrength);
        }
    }
}

/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/

/***********************************************************
 *  DefineObjectMaterials()
 *
 *  This method defines the Phong lighting material properties
 *  for each object in the scene. Materials control how objects
 *  respond to light sources through ambient, diffuse, specular,
 *  and shininess values.
 ***********************************************************/
void SceneManager::DefineObjectMaterials()
{
    // clear any existing materials
    m_objectMaterials.clear();

    // define wood material for the table surface with warm brown tones
    // ambient values provide base color in shadowed areas
    // diffuse creates the primary surface color under direct light
    // specular adds subtle reflection for polished wood appearance
    OBJECT_MATERIAL tableMat;
    tableMat.tag = "table";
    tableMat.ambientColor = glm::vec3(0.35f, 0.20f, 0.10f);
    tableMat.ambientStrength = 0.15f;
    tableMat.diffuseColor = glm::vec3(0.48f, 0.28f, 0.14f);
    tableMat.specularColor = glm::vec3(0.12f, 0.10f, 0.08f);
    tableMat.shininess = 16.0f;
    m_objectMaterials.push_back(tableMat);

    // define ceramic material for cup exterior with matte finish
    // higher ambient strength preserves texture pattern visibility in low light
    OBJECT_MATERIAL cupOuter;
    cupOuter.tag = "cupOuter";
    cupOuter.ambientColor = glm::vec3(0.45f, 0.44f, 0.46f);
    cupOuter.ambientStrength = 0.12f;
    cupOuter.diffuseColor = glm::vec3(0.38f, 0.38f, 0.43f);
    cupOuter.specularColor = glm::vec3(0.03f, 0.03f, 0.03f);
    cupOuter.shininess = 10.0f;
    m_objectMaterials.push_back(cupOuter);

    // define glossy ceramic material for cup interior and handle
    // high ambient strength prevents dark appearance inside the cup
    // elevated shininess creates realistic ceramic gloss
    OBJECT_MATERIAL cupInner;
    cupInner.tag = "cupInner";
    cupInner.ambientColor = glm::vec3(0.90f, 0.86f, 0.80f);
    cupInner.ambientStrength = 0.9f;
    cupInner.diffuseColor = glm::vec3(0.92f, 0.88f, 0.83f);
    cupInner.specularColor = glm::vec3(0.28f, 0.26f, 0.24f);
    cupInner.shininess = 64.0f;
    m_objectMaterials.push_back(cupInner);

    // define matte plastic material for monitor housing
    // low specular values prevent unrealistic shine on plastic surfaces
    OBJECT_MATERIAL monitorPlastic;
    monitorPlastic.tag = "monitorPlastic";
    monitorPlastic.ambientColor = glm::vec3(0.06f, 0.06f, 0.06f);
    monitorPlastic.ambientStrength = 0.18f;
    monitorPlastic.diffuseColor = glm::vec3(0.10f, 0.10f, 0.10f);
    monitorPlastic.specularColor = glm::vec3(0.04f, 0.04f, 0.04f);
    monitorPlastic.shininess = 16.0f;
    m_objectMaterials.push_back(monitorPlastic);

    // define matte plastic material for keyboard
    // very low specular values maintain dull appearance typical of keyboard surfaces
    OBJECT_MATERIAL keyboardPlastic;
    keyboardPlastic.tag = "keyboardPlastic";
    keyboardPlastic.ambientColor = glm::vec3(0.07f, 0.07f, 0.07f);
    keyboardPlastic.ambientStrength = 0.20f;
    keyboardPlastic.diffuseColor = glm::vec3(0.11f, 0.11f, 0.11f);
    keyboardPlastic.specularColor = glm::vec3(0.02f, 0.02f, 0.02f);
    keyboardPlastic.shininess = 12.0f;
    m_objectMaterials.push_back(keyboardPlastic);

    // define matte plastic material for mouse
    // slightly higher shininess distinguishes mouse from other plastic objects
    OBJECT_MATERIAL mousePlastic;
    mousePlastic.tag = "mousePlastic";
    mousePlastic.ambientColor = glm::vec3(0.06f, 0.06f, 0.06f);
    mousePlastic.ambientStrength = 0.18f;
    mousePlastic.diffuseColor = glm::vec3(0.72f, 0.50f, 0.58f);
    mousePlastic.specularColor = glm::vec3(0.04f, 0.04f, 0.04f);
    mousePlastic.shininess = 20.0f;
    m_objectMaterials.push_back(mousePlastic);
}

/***********************************************************
 *  SetupSceneLights()
 *
 *  This method configures all light sources for the scene,
 *  including position, color, intensity, and focal properties.
 *  A two-light setup is used to create depth while maintaining
 *  a subdued, realistic lighting environment.
 ***********************************************************/
void SceneManager::SetupSceneLights()
{
    // verify shader manager is available
    if (m_pShaderManager == nullptr)
        return;

    // set minimal global ambient light to provide base illumination
    // prevents completely black shadows while maintaining contrast
    m_pShaderManager->setVec3Value("globalAmbient", 0.015f, 0.015f, 0.015f);

    // configure primary directional light positioned above and to the right
    // soft diffuse values prevent overexposure and maintain natural appearance
    // specular disabled to avoid harsh highlights on curved surfaces
    m_pShaderManager->setVec3Value("lightSources[0].position", 6.0f, 8.0f, 9.0f);
    m_pShaderManager->setVec3Value("lightSources[0].ambientColor", 0.0f, 0.0f, 0.0f);
    m_pShaderManager->setVec3Value("lightSources[0].diffuseColor", 0.028f, 0.028f, 0.028f);
    m_pShaderManager->setVec3Value("lightSources[0].specularColor", 0.0f, 0.0f, 0.0f);
    m_pShaderManager->setFloatValue("lightSources[0].focalStrength", 55.0f);
    m_pShaderManager->setFloatValue("lightSources[0].specularIntensity", 0.0f);

    // configure secondary fill light positioned to the left
    // very low intensity provides subtle illumination to reduce harsh shadows
    // helps reveal detail on darker sides of objects
    m_pShaderManager->setVec3Value("lightSources[1].position", -7.0f, 5.0f, 2.0f);
    m_pShaderManager->setVec3Value("lightSources[1].ambientColor", 0.0f, 0.0f, 0.0f);
    m_pShaderManager->setVec3Value("lightSources[1].diffuseColor", 0.012f, 0.012f, 0.012f);
    m_pShaderManager->setVec3Value("lightSources[1].specularColor", 0.0f, 0.0f, 0.0f);
    m_pShaderManager->setFloatValue("lightSources[1].focalStrength", 70.0f);
    m_pShaderManager->setFloatValue("lightSources[1].specularIntensity", 0.0f);

    // disable additional light sources to maintain clean lighting setup
    // zero diffuse values effectively turn off these lights
    m_pShaderManager->setVec3Value("lightSources[2].position", 12.0f, 4.0f, -6.0f);
    m_pShaderManager->setVec3Value("lightSources[2].ambientColor", 0.0f, 0.0f, 0.0f);
    m_pShaderManager->setVec3Value("lightSources[2].diffuseColor", 0.0f, 0.0f, 0.0f);
    m_pShaderManager->setVec3Value("lightSources[2].specularColor", 0.0f, 0.0f, 0.0f);
    m_pShaderManager->setFloatValue("lightSources[2].focalStrength", 1.0f);
    m_pShaderManager->setFloatValue("lightSources[2].specularIntensity", 0.0f);

    m_pShaderManager->setVec3Value("lightSources[3].position", 0.0f, 0.0f, 0.0f);
    m_pShaderManager->setVec3Value("lightSources[3].ambientColor", 0.0f, 0.0f, 0.0f);
    m_pShaderManager->setVec3Value("lightSources[3].diffuseColor", 0.0f, 0.0f, 0.0f);
    m_pShaderManager->setVec3Value("lightSources[3].specularColor", 0.0f, 0.0f, 0.0f);
    m_pShaderManager->setFloatValue("lightSources[3].focalStrength", 1.0f);
    m_pShaderManager->setFloatValue("lightSources[3].specularIntensity", 0.0f);

    // enable lighting calculations in the shader
    m_pShaderManager->setBoolValue(g_UseLightingName, true);
}

/***********************************************************
 *  PrepareScene()
 *
 *  This method is called once before rendering begins to load
 *  all required mesh geometry, textures, materials, and lighting
 *  configuration into memory.
 ***********************************************************/
void SceneManager::PrepareScene()
{
    // load basic mesh primitives into memory
    // each mesh type only needs to be loaded once regardless of how many
    // times it appears in the scene
    m_basicMeshes->LoadBoxMesh();
    m_basicMeshes->LoadPlaneMesh();
    m_basicMeshes->LoadCylinderMesh();
    m_basicMeshes->LoadTaperedCylinderMesh();
    m_basicMeshes->LoadTorusMesh();
    m_basicMeshes->LoadSphereMesh();

    // load texture images from files and assign identifying tags
    // tags are used later to apply textures to specific objects
    CreateGLTexture("textures/dark_wood.jpg", "dark_wood");
    CreateGLTexture("textures/blue_cup.jpg", "blue_cup");
    CreateGLTexture("textures/marble.jpg", "marble");
    CreateGLTexture("textures/keyboard3.jpg", "keyboard_tex");
    CreateGLTexture("textures/matteblack4.jpg", "matte_black");
    CreateGLTexture("textures/background.jpg", "screen_tex");
    CreateGLTexture("textures/backwall.jpg", "wall_tex");

    // bind all loaded textures to OpenGL texture units
    BindGLTextures();

    // configure material properties and lighting for the scene
    DefineObjectMaterials();
    SetupSceneLights();
}

/***********************************************************
 *  RenderScene()
 *
 *  This method is called each frame to render all 3D objects
 *  in the scene. Each object is positioned, scaled, textured,
 *  and drawn using the appropriate mesh geometry.
 ***********************************************************/
void SceneManager::RenderScene()
{
    // set warm off-white background color
    glClearColor(0.92f, 0.88f, 0.80f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // declare transformation variables
    glm::vec3 scaleXYZ;
    float XrotationDegrees = 0.0f;
    float YrotationDegrees = 0.0f;
    float ZrotationDegrees = 0.0f;
    glm::vec3 positionXYZ;

    /****************************************************************
     * DESK TABLE SURFACE
     * Rendered using a plane mesh positioned at world origin.
     * Dark wood texture is tiled to maintain pattern detail across
     * the large surface area.
     ****************************************************************/
    scaleXYZ = glm::vec3(16.0f, 6.0f, 7.0f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    // apply tiled wood texture with 4x scaling to prevent stretching
    if (FindTextureSlot("dark_wood") >= 0)
    {
        SetShaderTexture("dark_wood");
        SetTextureUVScale(4.0f, 4.0f);
    }
    else
    {
        SetShaderColor(1, 1, 1, 1);
    }
    SetShaderMaterial("table");

    // disable face culling for plane to ensure visibility from all angles
    glDisable(GL_CULL_FACE);
    m_basicMeshes->DrawPlaneMesh();
    glEnable(GL_CULL_FACE);

    /****************************************************************
     * COFFEE CUP - Outer body
     * Rendered using a tapered cylinder mesh to create cup shape.
     * Rotated 180 degrees on X-axis to position narrow end at top.
     * Scaled equally on X and Z axes to maintain circular cross-section.
     ****************************************************************/
    scaleXYZ = glm::vec3(0.90f, 3.2f, 0.90f);
    XrotationDegrees = 180.0f;
    YrotationDegrees = 0.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(9.0f, 2.3f, 4.0f);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    // apply decorative pattern texture with vertical tiling
    if (FindTextureSlot("blue_cup") >= 0)
    {
        SetShaderTexture("blue_cup");
        SetTextureUVScale(2.0f, 1.0f);
    }
    else
    {
        SetShaderColor(0.20f, 0.32f, 0.55f, 1.0f);
    }
    SetShaderMaterial("cupOuter");
    m_basicMeshes->DrawTaperedCylinderMesh();

    /****************************************************************
     * COFFEE CUP - Handle
     * Rendered using a torus mesh to create rounded handle shape.
     * Positioned on right side of cup body and vertically centered
     * along the cup's height for realistic appearance.
     ****************************************************************/
    scaleXYZ = glm::vec3(0.45f, 0.53f, 0.35f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 180.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(9.62f, 1.35f, 4.45f);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    // apply light ceramic texture to match cup interior
    if (FindTextureSlot("marble") >= 0)
    {
        SetShaderTexture("marble");
        SetTextureUVScale(5.0f, 5.0f);
    }
    else
    {
        SetShaderColor(0.86f, 0.79f, 0.69f, 1.0f);
    }
    SetShaderMaterial("cupInner");

    // disable face culling to ensure torus is visible from all angles
    glDisable(GL_CULL_FACE);
    m_basicMeshes->DrawTorusMesh();
    glEnable(GL_CULL_FACE);

    /****************************************************************
     * COFFEE CUP - Interior surface
     * Rendered using a thin cylinder to represent liquid or interior.
     * Scaled slightly smaller than outer body to fit inside cup walls.
     * Slight Y-rotation adds visual interest to texture pattern.
     ****************************************************************/
    scaleXYZ = glm::vec3(0.88f, 0.04f, 0.86f);
    XrotationDegrees = 0.0f;
    YrotationDegrees = 60.0f;
    ZrotationDegrees = 0.0f;
    positionXYZ = glm::vec3(9.0f, 2.27f, 4.0f);
    SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

    // apply ceramic texture with subtle scaling
    if (FindTextureSlot("marble") >= 0)
    {
        SetShaderTexture("marble");
        SetTextureUVScale(0.75f, 0.75f);
    }
    else
    {
        SetShaderColor(0.86f, 0.79f, 0.69f, 1.0f);
    }
    SetShaderMaterial("cupInner");

    // disable face culling to ensure interior is visible
    glDisable(GL_CULL_FACE);
    m_basicMeshes->DrawCylinderMesh();
    glEnable(GL_CULL_FACE);

    /****************************************************************
     * COMPUTER MONITOR - Multi-component assembly
     * Consists of base, stand, bezel frame, and screen display.
     * All components share the same matte black plastic material
     * for visual consistency.
     ****************************************************************/
    {
        SetShaderMaterial("monitorPlastic");

        // apply matte black texture to all monitor components
        if (FindTextureSlot("matte_black") >= 0)
        {
            SetShaderTexture("matte_black");
            SetTextureUVScale(1.05f, 1.05f);
        }
        else
        {
            m_pShaderManager->setBoolValue("bUseTexture", false);
            SetShaderColor(0.12f, 0.12f, 0.12f, 1.0f);
        }

        // MONITOR BASE - Wide cylindrical base provides stability
        // positioned directly on table surface at world origin X-axis
        scaleXYZ = glm::vec3(3.2f, 0.30f, 1.8f);
        XrotationDegrees = 0.0f;
        YrotationDegrees = 0.0f;
        ZrotationDegrees = 0.0f;
        positionXYZ = glm::vec3(1.0f, 0.0f, 0.0f);
        SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

        glDisable(GL_CULL_FACE);
        m_basicMeshes->DrawCylinderMesh();
        glEnable(GL_CULL_FACE);

        // MONITOR STAND - Vertical support cylinder connects base to screen
        // positioned slightly behind base center for realistic weight distribution
        scaleXYZ = glm::vec3(0.4f, 1.8f, 0.3f);
        XrotationDegrees = 0.0f;
        YrotationDegrees = 0.0f;
        ZrotationDegrees = 0.0f;
        positionXYZ = glm::vec3(1.0f, 0.0f, -0.05f);
        SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

        m_basicMeshes->DrawCylinderMesh();

        // MONITOR BEZEL - Frame surrounding the screen
        // rendered as thick plane to give monitor depth and realistic appearance
        // rotated 90 degrees to stand vertically
        scaleXYZ = glm::vec3(6.5f, 0.35f, 3.5f);
        XrotationDegrees = 90.0f;
        YrotationDegrees = 0.0f;
        ZrotationDegrees = 0.0f;
        positionXYZ = glm::vec3(1.0f, 5.0f, -0.16f);
        SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

        glDisable(GL_CULL_FACE);
        m_basicMeshes->DrawPlaneMesh();
        glEnable(GL_CULL_FACE);

        // MONITOR SCREEN - Display surface showing background image
        // positioned slightly in front of bezel to avoid z-fighting
        // slightly smaller than bezel to represent screen inset
        scaleXYZ = glm::vec3(6.0f, 0.02f, 3.0f);
        XrotationDegrees = 90.0f;
        YrotationDegrees = 0.0f;
        ZrotationDegrees = 0.0f;
        positionXYZ = glm::vec3(1.0f, 5.0f, 0.02f);
        SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

        // apply desktop wallpaper texture to screen
        if (FindTextureSlot("screen_tex") >= 0)
        {
            SetShaderTexture("screen_tex");
            SetTextureUVScale(1.0f, 1.0f);
        }
        else
        {
            m_pShaderManager->setBoolValue("bUseTexture", false);
            SetShaderColor(0.0f, 0.0f, 0.0f, 1.0f);
        }

        glDisable(GL_CULL_FACE);
        m_basicMeshes->DrawPlaneMesh();
        glEnable(GL_CULL_FACE);

        m_pShaderManager->setBoolValue("bUseTexture", true);
    }

    /****************************************************************
     * KEYBOARD - Three-part assembly
     * Consists of bottom housing, key surface, and rear support stand.
     * Positioned in front of monitor on table surface.
     ****************************************************************/
    {
        SetShaderMaterial("monitorPlastic");

        // KEYBOARD BASE - Main housing providing structure and height
        // elevated slightly above table to prevent clipping
        scaleXYZ = glm::vec3(7.15f, 0.16f, 1.75f);
        XrotationDegrees = 0.0f;
        YrotationDegrees = 0.0f;
        ZrotationDegrees = 0.0f;
        positionXYZ = glm::vec3(0.0f, 0.08f, 4.70f);
        SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

        SetShaderTexture("matte_black");
        SetTextureUVScale(2.0f, 2.0f);

        glDisable(GL_CULL_FACE);
        m_basicMeshes->DrawBoxMesh();
        glEnable(GL_CULL_FACE);

        // KEYBOARD KEY SURFACE - Top layer displaying individual keys
        // thin box mesh positioned on top of base
        // textured with realistic keyboard image showing key layout
        scaleXYZ = glm::vec3(6.95f, 0.05f, 1.55f);
        XrotationDegrees = 0.0f;
        YrotationDegrees = 0.0f;
        ZrotationDegrees = 0.0f;
        positionXYZ = glm::vec3(0.0f, 0.14f, 4.70f);
        SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

        SetShaderTexture("keyboard_tex");
        SetTextureUVScale(1.0f, 1.0f);

        glDisable(GL_CULL_FACE);
        m_basicMeshes->DrawBoxMesh();
        glEnable(GL_CULL_FACE);

        // KEYBOARD REAR SUPPORT - Stand at back edge creating slight tilt
        // narrow box positioned at rear of keyboard for ergonomic angle
        scaleXYZ = glm::vec3(7.1f, 0.20f, 0.20f);
        XrotationDegrees = 0.0f;
        YrotationDegrees = 0.0f;
        ZrotationDegrees = 0.0f;
        positionXYZ = glm::vec3(0.0f, 0.10f, 3.85f);
        SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

        SetShaderTexture("matte_black");
        SetTextureUVScale(2.0f, 2.0f);

        glDisable(GL_CULL_FACE);
        m_basicMeshes->DrawBoxMesh();
        glEnable(GL_CULL_FACE);
    }

    /****************************************************************
     * COMPUTER MOUSE - Three-part assembly
     * Consists of main body, button divider line, and scroll wheel.
     * Positioned between keyboard and coffee cup on table.
     * Lighting disabled for this object to maintain visibility of
     * small details and prevent unwanted highlights.
     ****************************************************************/
    {
        // disable lighting for mouse to preserve detail visibility
        m_pShaderManager->setBoolValue("bUseLighting", false);
        m_pShaderManager->setBoolValue("bUseTexture", false);

        // MOUSE BODY - Main shell using scaled sphere for ergonomic shape
        // squashed vertically and stretched horizontally to create oval form
        scaleXYZ = glm::vec3(0.75f, 0.52f, 0.9f);
        XrotationDegrees = 0.0f;
        YrotationDegrees = 0.0f;
        ZrotationDegrees = 0.0f;
        positionXYZ = glm::vec3(5.6f, 0.15f, 4.5f);
        SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

        if (FindTextureSlot("matte_black") >= 0)
        {
            SetShaderTexture("matte_black");
            SetTextureUVScale(2.0f, 2.0f);
        }
        else
        {
            m_pShaderManager->setBoolValue("bUseTexture", false);
            SetShaderColor(0.12f, 0.12f, 0.12f, 1.0f);
        }

        glDisable(GL_CULL_FACE);
        m_basicMeshes->DrawSphereMesh();
        glEnable(GL_CULL_FACE);

        // MOUSE BUTTON DIVIDER - Thin line separating left and right buttons
        // small box mesh positioned slightly above mouse surface
        // depth test disabled to ensure line remains visible
        scaleXYZ = glm::vec3(0.012f, 0.012f, 0.28f);
        XrotationDegrees = 0.0f;
        YrotationDegrees = 0.0f;
        ZrotationDegrees = 0.0f;
        positionXYZ = glm::vec3(5.6f, 0.655f, 4.43f);
        SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

        SetShaderColor(0.02f, 0.02f, 0.02f, 1.0f);

        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        m_basicMeshes->DrawBoxMesh();
        glEnable(GL_CULL_FACE);
        glEnable(GL_DEPTH_TEST);

        // MOUSE SCROLL WHEEL - Cylinder rotated to horizontal orientation
        // positioned at center-front of mouse body
        scaleXYZ = glm::vec3(0.2f, 0.10f, 0.19f);
        XrotationDegrees = 0.0f;
        YrotationDegrees = 0.0f;
        ZrotationDegrees = 90.0f;
        positionXYZ = glm::vec3(5.65f, 0.52f, 4.25f);
        SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);

        SetShaderColor(0.08f, 0.08f, 0.08f, 1.0f);

        glDisable(GL_CULL_FACE);
        m_basicMeshes->DrawCylinderMesh();
        glEnable(GL_CULL_FACE);
    }
}


