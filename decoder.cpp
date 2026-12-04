#include "frame_server.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define DEFAULT_FACE_DETECT_MODEL "seeta_fd_frontal_v1.0.bin"

// Resolve the face detection model to an absolute path so the generated
// face_detection script works from any directory. FACE_DETECT_MODEL overrides
// the default (a file in the current directory). Returns false if the model
// file cannot be opened: facedetect crashes without it.
static bool resolve_face_detect_model(std::string &model_path)
{
	const char* env_model = getenv("FACE_DETECT_MODEL");
	const char* model = (env_model && *env_model) ? env_model : DEFAULT_FACE_DETECT_MODEL;

	FILE* model_file = fopen(model, "rb");
	if(!model_file) {
		printf("face detection model '%s' not found (set FACE_DETECT_MODEL to its path)\n", model);
		return false;
	}
	fclose(model_file);

#ifdef _WIN32
	char full_path[_MAX_PATH];
	if(_fullpath(full_path, model, _MAX_PATH))
		model_path = full_path;
	else
		model_path = model;
#else
	char full_path[PATH_MAX];
	if(realpath(model, full_path))
		model_path = full_path;
	else
		model_path = model;
#endif
	return true;
}


int main(int argc, char** argv)
{
	if(argc < 3)
	{
		printf("decode [video]\n");
		exit(1);		
	}

	std::string src_file = std::string(argv[2]);
	std::string mode = std::string(argv[1]);
	if(strcmp(mode.c_str(),"hist") == 0) {
		{
			FrameServer frame_server;
			printf("create histogram...\n");
			if (frame_server.Parse(src_file) != 0)
			{
				printf("decode error!\n");
			}
		}		
	} 
	else if(strcmp(mode.c_str(),"rank") == 0)
	{
		// rank <video> [frames]: how many frames to choose for face detection,
		// which thumb writes to dump/ (150 for face detection). By default
		// none: there is no face detection, and thumb writes only the
		// thumbnail frames (dumpt/).
		uint32_t select_frames = 0;
		if(argc > 3)
			select_frames = (uint32_t)strtoul(argv[3], nullptr, 10);

		printf("rank frames...\n");
		std::string hist_filename = "hist.dat";
		FrameServer local_server;
		RGBHistogram &global_hist = local_server.get_global_histogram();
		global_hist.load(hist_filename);
		global_hist.init_frame_scoring();		

		if (local_server.Parse(src_file, 3, select_frames) != 0)
		{
			printf("decode error!\n");
		}
	}
	else if(strcmp(mode.c_str(),"thumb") == 0)
	{
		printf("write selected frames...\n");
		FrameServer local_server;			
		RGBHistogram &global_hist = local_server.get_global_histogram();
		global_hist.init_frame_selection();		

		if (local_server.Parse(src_file, 4) != 0)
		{
			printf("decode error!\n");
		}
	}
	else if(strcmp(mode.c_str(),"face") == 0)
	{
		printf("face detection on selected frames...\n");
		FrameServer local_server;			
		RGBHistogram &global_hist = local_server.get_global_histogram();
		global_hist.init_frame_selection();		

		std::string model_path;
		if(!resolve_face_detect_model(model_path) ||
		   !global_hist.generate_face_detection_script(model_path))
			printf("face detection script error!\n");
		
	}
	else if(strcmp(mode.c_str(),"facepull") == 0)
	{
		printf("face extraction on selected frames...\n");
		FrameServer local_server;			
		RGBHistogram &global_hist = local_server.get_global_histogram();
		global_hist.init_frame_selection();		

		if(!global_hist.extract_face_bitmaps())		
			printf("face extraction script error!\n");
		
	}
	else if(strcmp(mode.c_str(),"facesel") == 0)
	{
		printf("face selection...\n");				
		

		if(RGBHistogram::select_final_faces())		
			printf("face extraction script error!\n");
		
	}
	else if(strcmp(mode.c_str(),"facealbum") == 0)
	{
		printf("face album...\n");				
		

		if(RGBHistogram::make_face_album())		
			printf("face extraction script error!\n");
		
	}
	return 0;
}