extends Node

func _ready() -> void:
    var interface := XRServer.find_interface("OpenXR")
    if interface and interface.is_initialized():
        get_viewport().use_xr = true
    elif interface:
        if interface.initialize():
            get_viewport().use_xr = true
        else:
            push_warning("OpenXR did not initialize. Run on a supported headset/runtime.")
    else:
        push_warning("OpenXR interface unavailable. Enable the OpenXR plugin in the Godot editor.")
