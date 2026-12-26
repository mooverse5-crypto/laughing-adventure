extends XROrigin3D
## Gorilla Tag style arm-swing locomotion + basic climbing.
## Swing arms while gripping (or always) to push yourself. Reach up / side and
## grip near surfaces to climb. Jump by swinging both arms upward quickly.

@export var swing_strength := 4.8
@export var max_horizontal_speed := 6.5
@export var friction := 3.2
@export var air_friction := 0.6
@export var gravity := 12.0
@export var climb_strength := 5.5
@export var climb_reach := 0.55
@export var jump_boost := 3.8
@export var ground_y := 0.0          # approximate floor height relative to origin
@export var player_height := 1.65

var velocity := Vector3.ZERO
var previous_left := Vector3.ZERO
var previous_right := Vector3.ZERO
var grounded := true
var climbing := false
var climb_hand_left := false
var climb_hand_right := false

func _physics_process(delta: float) -> void:
	var left := get_node_or_null("LeftHand") as XRController3D
	var right := get_node_or_null("RightHand") as XRController3D
	if left == null or right == null:
		return

	var grip_l := left.get_float("grip") if left.is_button_pressed("grip") or left.get_float("grip") > 0.5 else 0.0
	var grip_r := right.get_float("grip") if right.is_button_pressed("grip") or right.get_float("grip") > 0.5 else 0.0
	# Fallback for controllers that expose squeeze differently
	if grip_l < 0.01:
		grip_l = 1.0 if left.is_button_pressed("grip_button") else 0.0
	if grip_r < 0.01:
		grip_r = 1.0 if right.is_button_pressed("grip_button") else 0.0

	var left_pos := left.global_position
	var right_pos := right.global_position

	# --- Arm swing propulsion (Gorilla Tag core) ---
	var movement := Vector3.ZERO
	var active_hands := 0
	if previous_left != Vector3.ZERO:
		var delta_l := previous_left - left_pos
		# Stronger when gripping, still works without (weaker free-swing)
		var mult_l := 1.35 if grip_l > 0.4 else 0.55
		movement += delta_l * mult_l
		active_hands += 1
	if previous_right != Vector3.ZERO:
		var delta_r := previous_right - right_pos
		var mult_r := 1.35 if grip_r > 0.4 else 0.55
		movement += delta_r * mult_r
		active_hands += 1

	# Horizontal swing force
	var horiz := Vector3(movement.x, 0.0, movement.z)
	if active_hands > 0:
		velocity += horiz * (swing_strength / maxf(delta, 0.001))

	# Vertical swing can give a small hop / help climbing
	var vert := movement.y
	if vert < -0.04 and active_hands >= 1:  # arms moving upward relative to body = jump impulse
		velocity.y += -vert * jump_boost * 0.6

	# --- Climbing: when gripping and hand is near a "surface" (height test + forward) ---
	climbing = false
	climb_hand_left = false
	climb_hand_right = false
	var head_y := global_position.y + player_height
	# Simple climb: if hand is high or extended and gripping, treat nearby geometry as climbable
	# (In a full game you would raycast against collision. Here we use height + lateral reach.)
	if grip_l > 0.45:
		var hand_rel_l := left_pos - global_position
		if hand_rel_l.y > 0.35 or hand_rel_l.length() > climb_reach:
			climb_hand_left = true
			climbing = true
			# Pull body toward the hand
			var pull := (left_pos - (global_position + Vector3(0, player_height * 0.55, 0)))
			velocity += pull.normalized() * climb_strength * grip_l * delta * 18.0
			velocity.y = maxf(velocity.y, pull.y * 2.2)
	if grip_r > 0.45:
		var hand_rel_r := right_pos - global_position
		if hand_rel_r.y > 0.35 or hand_rel_r.length() > climb_reach:
			climb_hand_right = true
			climbing = true
			var pull := (right_pos - (global_position + Vector3(0, player_height * 0.55, 0)))
			velocity += pull.normalized() * climb_strength * grip_r * delta * 18.0
			velocity.y = maxf(velocity.y, pull.y * 2.2)

	# --- Gravity & ground ---
	if not climbing:
		velocity.y -= gravity * delta
	else:
		# While climbing, damp vertical fall
		velocity.y = move_toward(velocity.y, 0.0, 8.0 * delta)

	# Cap horizontal speed
	var hvel := Vector3(velocity.x, 0.0, velocity.z)
	if hvel.length() > max_horizontal_speed:
		hvel = hvel.normalized() * max_horizontal_speed
		velocity.x = hvel.x
		velocity.z = hvel.z

	# Integrate
	global_position += velocity * delta

	# Simple ground snap
	if global_position.y < ground_y:
		global_position.y = ground_y
		velocity.y = 0.0
		grounded = true
	else:
		grounded = false

	# Friction
	var fric := friction if grounded else air_friction
	if not climbing:
		velocity.x = move_toward(velocity.x, 0.0, fric * delta)
		velocity.z = move_toward(velocity.z, 0.0, fric * delta)

	previous_left = left_pos
	previous_right = right_pos
