import bpy
import json
import math
import mathutils
import os

cameras_data = []

for obj in bpy.context.scene.objects:
    if obj.type == 'CAMERA':
        cam_data = obj.data
        matrix = obj.matrix_world
        
        # 1. Position in Blender (Eye)
        pos = matrix.to_translation()
        
        # 2. Target vector (Calculated from -Z camera forward vector in Blender)
        target = pos + (matrix.to_quaternion() @ mathutils.Vector((0.0, 0.0, -1.0)))
        
        # 3. Up vector (+Y direction in Blender camera space)
        up = matrix.to_quaternion() @ mathutils.Vector((0.0, 1.0, 0.0))
        
        # 4. Field of View (horizontal FOV converted from radians to degrees)
        fov = math.degrees(cam_data.angle)

        # Convert Blender (+Z up) to OpenGL (+Y up): (x, z, -y)
        eye_gl = [round(pos.x, 3), round(pos.z, 3), round(-pos.y, 3)]
        center_gl = [round(target.x, 3), round(target.z, 3), round(-target.y, 3)]
        up_gl = [round(up.x, 3), round(up.z, 3), round(-up.y, 3)]

        cameras_data.append({
            "name": obj.name,
            "eye": eye_gl,
            "center": center_gl,
            "up": up_gl,
            "fov": round(fov, 2),
            "near": cam_data.clip_start,
            "far": cam_data.clip_end
        })

output_path = bpy.path.abspath("//cameras.json")

os.makedirs(os.path.dirname(output_path), exist_ok=True)

with open(output_path, "w") as f:
    json.dump(cameras_data, f, indent=4)

print(f"[SUCCESS] Exported {len(cameras_data)} camera(s) to: {output_path}")