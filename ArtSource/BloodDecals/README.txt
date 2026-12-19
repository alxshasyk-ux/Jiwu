血迹贴花材质包（Unreal Engine 5.9）

内容浏览器目录：/Game/Art/Generated/BloodDecals
母材质：M_BloodDecal_Master（Deferred Decal / Translucent）
Instances/Smear：掌部拖抹、细长拖痕、斜向擦抹、向下涂抹，各有Fresh/Dried两套。
Instances/Spray：扇形喷溅、放射飞溅、侧向喷溅、喷溅流挂，各有Fresh/Dried两套。
共8种形状、16个材质实例，2张带真实透明通道的RGBA图集。

使用：将某个MI材质实例从内容浏览器拖到墙面或地面，创建贴花。
如拖放没有自动创建贴花，添加Decal Actor，把实例赋给Decal Material。
缩放Decal Size调整大小和投射深度，旋转Actor调整朝向。
投射盒的深度尽量贴合接收表面，避免穿透到墙后。
接收物体须开启Receives Decals；基础材质需允许接收相应DBuffer颜色和粗糙度。

参数：
BloodTint：颜色；Fresh偏红，Dried偏暗棕。
Opacity：深浅/覆盖率，0到1。
Roughness：0更湿亮，1更干哑。
Specular：高光强度。
BloodAtlas和ShapeUVOffset：形状选择，预设已设置好；一般无需修改。
图集按左上、右上、左下、右下排列，偏移分别为(0,0)、(.5,0)、(0,.5)、(.5,.5)。

原始生成PNG保留透明通道，未用程序重绘或裁切。
每张1254×1254，单形状约627×627。为保留原始像素及透明边缘，导入时禁用mip与streaming。
贴花不包含动态血液模拟。
生成方式：内置image_gen，提示词见prompts.json。
build_unreal.py是可复现的UE导入脚本，assets.json记录导入结果和参数校验。

血迹材质包.zip：已包含完整Content/Art/Generated/BloodDecals及源图、说明和脚本。
此项目中已安装，无需再次解压。
拷贝到其他UE5.9项目时，解压到项目根目录，保留Content下的目录结构。
验证结果：PCD3D_SM6材质着色器编译零错误，16个实例父材质、贴图、UV偏移和标量参数均已核对。
尚未摆放到游戏关卡，也未进行场景光照下的视觉验证。
