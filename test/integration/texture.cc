/*
 * Copyright (C) 2026 Open Source Robotics Foundation
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
*/

#include <gtest/gtest.h>

#include <string>

#include "CommonRenderingTest.hh"

#include <gz/common/Filesystem.hh>
#include <gz/common/TempDirectory.hh>
#include <gz/utils/ExtraTestMacros.hh>

#include "gz/rendering/Camera.hh"
#include "gz/rendering/Image.hh"
#include "gz/rendering/Material.hh"
#include "gz/rendering/PixelFormat.hh"
#include "gz/rendering/Scene.hh"
#include "gz/rendering/Visual.hh"

using namespace gz;
using namespace rendering;

class TextureTest: public CommonRenderingTest
{
};

/////////////////////////////////////////////////
/// Textures of different directories that share a file name stay apart
TEST_F(TextureTest, GZ_UTILS_TEST_DISABLED_ON_WIN32(SameFileName))
{
  common::TempDirectory temp("texture", "gz-rendering", true);
  ASSERT_TRUE(temp.Valid());

  ScenePtr scene = engine->CreateScene("scene");
  ASSERT_NE(nullptr, scene);
  scene->SetAmbientLight(1, 1, 1);
  VisualPtr root = scene->RootVisual();

  CameraPtr camera = scene->CreateCamera();
  ASSERT_NE(nullptr, camera);
  camera->SetImageWidth(200);
  camera->SetImageHeight(100);
  root->AddChild(camera);

  // the red box is on the left half of the image, the blue one on the right
  double y = 1.0;
  for (const std::string color : {"red", "blue"})
  {
    const std::string directory = common::joinPaths(temp.Path(), color);
    const std::string texture = common::joinPaths(directory, "texture.png");
    ASSERT_TRUE(common::createDirectories(directory));
    ASSERT_TRUE(common::copyFile(common::joinPaths(
        std::string(PROJECT_SOURCE_PATH), "test", "media", "materials",
        "textures", color + "_texture.png"), texture));

    MaterialPtr material = scene->CreateMaterial();
    material->SetAmbient(1.0, 1.0, 1.0);
    material->SetDiffuse(1.0, 1.0, 1.0);
    material->SetTexture(texture);

    VisualPtr box = scene->CreateVisual();
    box->AddGeometry(scene->CreateBox());
    box->SetWorldPosition(3.0, y, 0.0);
    box->SetLocalScale(1.0, 2.0, 2.0);
    box->SetMaterial(material);
    root->AddChild(box);
    y = -y;
  }

  Image image = camera->CreateImage();
  camera->Capture(image);
  const unsigned char *data = image.Data<unsigned char>();
  const unsigned int bpp = PixelUtil::BytesPerPixel(camera->ImageFormat());
  const unsigned int row = 50u * camera->ImageWidth() * bpp;
  const unsigned char *left = data + row + 60u * bpp;
  const unsigned char *right = data + row + 140u * bpp;

  EXPECT_GT(left[0], left[2]);
  EXPECT_GT(right[2], right[0]);

  engine->DestroyScene(scene);
}
