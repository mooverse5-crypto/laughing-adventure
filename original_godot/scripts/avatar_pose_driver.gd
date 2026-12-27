extends Node
## Drives the imported skinned chimp toward the player's headset and tracked hands.
## Improved arm reach so hands actually follow controllers for climbing / swinging.

@export var skeleton_path: NodePath
@export var camera_path: NodePath
@export var left_controller_path: NodePath
@export var right_controller_path: NodePath
@export var arm_stretch := 1.05   # slight stretch so hands reach controllers

var skeleton: Skeleton3D
var camera: XRCamera3D
var left_controller: XRController3D
var right_controller: XRController3D
var bone_ids := {}

func _ready() -> void:
	skeleton = _find_skeleton(get_parent())
	camera = get_node_or_null(camera_path) as XRCamera3D
	left_controller = get_node_or_null(left_controller_path) as XRController3D
	right_controller = get_node_or_null(right_controller_path) as XRController3D
	if skeleton:
		for bone_name in ["Head", "UpperArm.L", "ForeArm.L", "Hand.L", "UpperArm.R", "ForeArm.R", "Hand.R", "Hips", "Spine"]:
			bone_ids[bone_name] = skeleton.find_bone(bone_name)

func _find_skeleton(root: Node) -> Skeleton3D:
	if root is Skeleton3D:
		return root
	for child in root.get_children():
		var found := _find_skeleton(child)
		if found:
			return found
	return null

func _process(_delta: float) -> void:
	if not skeleton:
		return
	if camera:
		var head_id: int = bone_ids.get("Head", -1)
		if head_id >= 0:
			var local_basis := skeleton.global_transform.basis.inverse() * camera.global_transform.basis
			skeleton.set_bone_pose_rotation(head_id, local_basis.get_rotation_quaternion())
	_drive_arm("UpperArm.L", "ForeArm.L", "Hand.L", left_controller)
	_drive_arm("UpperArm.R", "ForeArm.R", "Hand.R", right_controller)

func _drive_arm(upper_name: String, fore_name: String, hand_name: String, controller: XRController3D) -> void:
	if not controller:
		return
	var hand_id: int = bone_ids.get(hand_name, -1)
	var upper_id: int = bone_ids.get(upper_name, -1)
	if hand_id < 0:
		return
	# Orient the hand bone to the controller
	var local_basis := skeleton.global_transform.basis.inverse() * controller.global_transform.basis
	skeleton.set_bone_pose_rotation(hand_id, local_basis.get_rotation_quaternion())
	# Simple two-bone approximate: point upper arm toward controller for better reach
	if upper_id >= 0:
		var shoulder_global := skeleton.global_transform * skeleton.get_bone_global_pose(upper_id)
		var to_hand := controller.global_position - shoulder_global.origin
		if to_hand.length() > 0.05:
			var target_dir := to_hand.normalized()
			var current_forward := -shoulder_global.basis.z  # approximate
			var rot = Quaternion(current_forward, target_dir)
			var local_rot := skeleton.global_transform.basis.inverse() * rot
			skeleton.set_bone_pose_rotation(upper_id, local_rot)
