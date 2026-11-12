def can_build(env, platform):
    env.module_add_dependencies("shared_sounds", ["mp3", "vorbis"], True)
    return True


def configure(env):
    pass


def get_doc_classes():
    return ["SharedSound"]


def get_doc_path():
    return "doc_classes"
