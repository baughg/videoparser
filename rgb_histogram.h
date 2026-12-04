#ifndef RGB_HISTOGRAM_H
#define RGB_HISTOGRAM_H

#include "histogram.h"
#include <string>
#ifdef VIDEOPARSER_FAST_CLASS
#include "fast_classifier.h"
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <utility>
#endif

namespace Colour
{
	typedef struct rgba
	{
		uint8_t r;
		uint8_t g;
		uint8_t b;
		uint8_t a;
	}rgba;

	typedef struct bgra
	{
		uint8_t b;
		uint8_t g;
		uint8_t r;
		uint8_t a;
	}bgra;

	typedef struct canvas_image
	{
		uint32_t width;
		uint32_t height;
		uint32_t planes;
		uint8_t* data;
		uint32_t occupied;
	}canvas_image;

	typedef struct histogram_file_header
	{
		histogram_file_header()
		{
			colours = 0;
			width = 0;
			height = 0;
			frames = 0;
		}

		uint32_t colours;
		uint32_t width;
		uint32_t height;
		uint32_t frames;
	}histogram_file_header;

	typedef struct frame_score
	{
		double score;
		uint32_t frame;
	}frame_score;

	typedef struct frame_rank
	{
		frame_rank()
		{
		}
		uint32_t rank;
		uint32_t frame;
	}frame_rank;
}

typedef struct facebox
{
	unsigned x;
	unsigned y;
	unsigned width;
	unsigned height;
	float score;
}facebox;

typedef struct face_crop
{	
	unsigned width;
	unsigned height;
	unsigned frame;
	unsigned index;
	unsigned pixels;
	float score;
}face_crop;

class RGBHistogram :	public Histogram
{
public:
	RGBHistogram(void);
	~RGBHistogram(void);
	bool update(uint8_t* rgb_ptr, uint32_t count);
	bool score(uint8_t* rgb_ptr, uint32_t count);
	void save(std::string out_name, uint32_t width = 0, uint32_t height = 0);
	void load(std::string out_name);
	void clear();
	void select_best_frames(const uint32_t frames_chosen);
	void select_best_frames_thumb(const uint32_t frames_chosen);
	void init_frame_scoring();
	void init_frame_selection();
	Colour::canvas_image & canvas();
	Colour::canvas_image & hilbert_canvas();
	Colour::canvas_image & sorted_canvas();
	Colour::canvas_image & hilbert_sorted_canvas();
	Colour::canvas_image & make_colour_groups();
	bool save_this_frame(const uint32_t &frame, bool &end_read, uint32_t &rank);
	bool save_this_frame_thumb(const uint32_t &frame, bool &end_read, uint32_t &rank);
	bool generate_face_detection_script(std::string model_file);
	bool extract_face_bitmaps();
	void get_image_crop(facebox &box, 
		int &width, 
		int &height, 
		std::vector<uint8_t> &crop_image, 
		std::vector<uint8_t> &full_image,
		int &crop_width,
		int &crop_height);

	static bool select_final_faces();
	static bool make_face_album();
protected:
	bool save_frame_rank(bool thumb=false);
	bool load_frame_rank(bool thumb=false);
	void log_probability();
	void init();
	std::vector<uint32_t> canvas_data_;
	Colour::canvas_image canvas_image_;
	Colour::histogram_file_header histogram_file_header_;
	std::vector<Colour::frame_score> frame_scores_;
	std::vector<Colour::frame_score> frame_selected_;
	std::vector<Colour::frame_score> frame_selected_thumb_;
	uint32_t frame_no_;
	uint32_t frame_no_thumb_;
	uint32_t select_frame_count_;
	uint32_t select_frame_count_thumb_;
	uint32_t score_width_;
	uint32_t score_height_;
	std::vector<Colour::frame_rank> frame_ranks_;
	std::vector<Colour::frame_rank> frame_ranks_thumb_;
	// What fast_class makes of the frames (see score): the class weight of
	// every class_step_-th frame scored, its most likely class (0 when not
	// classified) and which frames are too dark to be wanted.
	void load_class_model();
	void apply_class_scores();
	void report_selected_classes(const std::vector<Colour::frame_rank> &ranks, const char* what);
	bool class_model_loaded_ = false;
	bool class_scores_applied_ = false;
	uint32_t class_step_ = 15;
	std::vector<double> class_weights_;
	std::vector<float> class_value_;
	std::vector<uint8_t> class_best_;
	std::vector<uint8_t> frame_dark_;
#ifdef VIDEOPARSER_FAST_CLASS
	// The classifier runs on its own thread: score queues a copy of each
	// frame to classify, and the thread fills class_value_ and class_best_
	// in frame order. finish_class_thread waits for it.
	void start_class_thread();
	void finish_class_thread();
	void class_thread_main();
	GB::FastClassifier class_model_;
	std::thread class_thread_;
	std::mutex class_mutex_;
	std::condition_variable class_queued_;
	std::condition_variable class_taken_;
	std::deque<std::vector<uint8_t>> class_queue_;
	bool class_input_done_ = false;
	uint32_t class_width_ = 0;
	uint32_t class_height_ = 0;
#endif
};
#endif

