extends EditorPlugin

func _enter_tree() -> void:
	print("[quest_pico_camera] Editor plugin loaded.")

func _exit_tree() -> void:
	print("[quest_pico_camera] Editor plugin unloaded.")
