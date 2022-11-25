#include <mage/data/format.h>
#include <mage/data/pod.h>

#include <mage/data/binary.h>
#include <mage/data/plain.h>
#include <iostream>
#include <fstream>

// Example polymorphic data type
struct Component {
	virtual ~Component() {};

	virtual int get_weight() = 0;
};

struct Renderer {
	virtual ~Renderer() {};

	virtual int get_code() = 0;
};

struct Vec {
	int x, y;

	MAKE_POD_FRIEND_LOADER(Vec,
		POD_FIELD(x), POD_FIELD(y)
	);
};

struct RendA : Renderer, mage::data::serializable<RendA, Renderer> {
	struct params_t : mage::data::params_base {
		std::string filename = "";
		int width;
		int height;
		double scale;

		params_t() {}
		params_t(const std::string& s, int w, int h, double s2) : filename(s), width(w), height(h), scale(s2) {}

		MAKE_POD_FRIEND_LOADER(params_t,
			POD_FIELD(filename),
			POD_FIELD(width),
			POD_FIELD(height),
			POD_FIELD(scale)
		);
	} renderer_params;

	RendA(const params_t &p) : renderer_params(p) {}

	std::unique_ptr<mage::data::params_base> serialize(mage::data::serializer &) const override {
		return std::make_unique<params_t>(renderer_params);
	}

	static std::shared_ptr<RendA> create_from_params(params_t&& p, mage::data::serializer& s) {
		return std::make_shared<RendA>(p);
	}

	int get_code() override {
		std::cout << renderer_params.filename << "\n";
		return 2;
	}
};

static auto rend_a_renderer = mage::data::register_serializable<RendA, Renderer>("game::RendA");

struct CompA : Component, Renderer, mage::data::serializable<CompA, Component, Renderer> {
	struct params_t : mage::data::params_base {
		int a;
		bool b;
		Vec pos;

		params_t() {}
		params_t(int a, bool b) : a(a), b(b) {}

		MAKE_POD_FRIEND_LOADER(params_t,
			POD_FIELD(a),
			POD_FIELD(b),
			POD_FIELD(pos)
		)
	} x;

	CompA(const params_t& p) : x(p) {}

	std::unique_ptr<mage::data::params_base> serialize(mage::data::serializer &) const override {
		return std::make_unique<params_t>(x);
	}

	static std::shared_ptr<CompA> create_from_params(params_t&& p, mage::data::serializer& s) {
		return std::make_shared<CompA>(p);
	}

	int get_weight() override {
		return x.a;
	}

	int get_code() override { 
		return 1; 
	}
};

static auto comp_a_component = mage::data::register_serializable<CompA, Component, Renderer>("game::CompA");

struct CompB : Component, mage::data::serializable<CompB, Component> {
	struct params_t : mage::data::params_base {
		int a;
		bool b;
		mage::data::shared_ref<Component> additional;
		mage::data::unique_ref<Renderer> rend;

		params_t() {}
		params_t(int a, bool b) : a(a), b(b) {}

		MAKE_POD_FRIEND_LOADER(params_t,
			POD_FIELD(a),
			POD_FIELD(b),
			POD_FIELD(additional),
			POD_FIELD(rend)
		)
	} x;

	std::shared_ptr<Component> subcomp;
	std::shared_ptr<Renderer> subrend;

	CompB(const params_t& p) : x(p) {}

	std::unique_ptr<mage::data::params_base> serialize(mage::data::serializer &s) const override {
		auto y = std::make_unique<params_t>(x);
		y->additional = subcomp;
		y->rend = subrend;
		return y;
	}

	static std::shared_ptr<CompB> create_from_params(params_t&& p, mage::data::serializer& s) {
		auto res = std::make_shared<CompB>(p);
		res->subcomp = s.resolve_reference(p.additional);
		res->subrend = s.resolve_reference(p.rend);
		return res;
	}

	int get_weight() override {
		std::cout << "\nrenderer has code: " << subrend->get_code() << "\n";
		return x.a + (subcomp ? subcomp->get_weight() : 0);
	}
};

static auto comp_b_component = mage::data::register_serializable<CompB, Component>("game::CompB");

struct Entity final : mage::data::serializable<Entity> {
	struct params_t : mage::data::params_base {
		Vec pos{};
		std::vector<mage::data::shared_ref<Component>> components;

		params_t() {}

		MAKE_POD_FRIEND_LOADER(params_t,
			POD_FIELD(pos),
			POD_FIELD(components)
		);
	};

	Vec pos;
	std::vector<std::shared_ptr<Component>> components;

	Entity(Vec position) : pos(position) {}
	void attach(const std::shared_ptr<Component> &c) {
		components.push_back(c);
	}

	static std::shared_ptr<Entity> create_from_params(params_t&& p, mage::data::serializer& s) {
		auto res = std::make_shared<Entity>(p.pos);
		for (auto& x : p.components) res->attach(s.resolve_reference(x));
		return res;
	}

	std::unique_ptr<mage::data::params_base> serialize(mage::data::serializer &s) const override {
		auto y = std::make_unique<params_t>();
		y->pos = pos;
		for (const auto& x : components) y->components.push_back(x);
		return y;
	}
};

static auto entity_ = mage::data::register_serializable<Entity>("Entity");

int main() {
   //auto compa = std::make_shared<CompA>(CompA::params_t {
   //	3, true
   //});

   //auto renderer2 = std::make_shared<RendA>(RendA::params_t {
   //	"asdf",
   //	3, 4,
   //	6.2
   //});

   //auto compb1 = CompB(CompB::params_t {123, false});
   //auto compb2 = CompB(CompB::params_t {456, true});

   //compb1.subrend = compa;
   //compb2.subcomp = compa;
   //compb2.subrend = renderer2;

   //auto serz = mage::data::serializer();
   //serz.add_object<Component>(compa.get());
   //serz.add_object<Component>(&compb1);
   //serz.add_object<Component>(&compb2);
   //auto res = serz.write_to();

   //std::ofstream of("test2.bin", std::ios::binary | std::ios::out);
   //auto as_value = mage::data::value_t(std::make_unique<mage::data::collection_node>(std::move(res)));

   //mage::data::write_to_stream(as_value, of);

    std::ifstream ifs{"test"};
    auto colnode = mage::data::read_from_text(ifs);

    auto serz = mage::data::serializer();
    serz.load_from(colnode.as_subnode<mage::data::collection_node>());

    std::vector<std::shared_ptr<Entity>> entrs;
    serz.for_all_loaded<Entity>([&](const auto& x){entrs.push_back(x);});

    for (auto& y : entrs) {
		std::cout << "---- ent ---\n";
		std::cout << y->pos.x << " " << y->pos.y << "\n";
		for (auto& x : y->components) {
			std::cout << "weight: " << x->get_weight() << "\n";
		}
		std::cout << "------------\n";
    }

	serz = mage::data::serializer();

	for (const auto& x : entrs) serz.add_object(x.get());
	mage::data::value_t colnode2 = serz.write_to();

	mage::data::write_to_text(colnode2, std::cout);
}
