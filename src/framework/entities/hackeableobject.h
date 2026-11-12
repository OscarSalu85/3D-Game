#pragma once

#include "framework/includes.h"
#include "framework/framework.h"
#include "framework/entities/entitymesh.h"
#include "framework/entities/content.h"
#include "framework/entities/functions.h"
#include "framework/entities/content.h"
#include "framework/extra/json.h"

using json = nlohmann::json;

class HackeableObject {
public:
	HackeableObject() {};           
	virtual ~HackeableObject() {};  
	std::string name;

	bool open = true;
	bool ontop = false;

	bool ontopao = false;
	bool ontopfiles = false;
	bool ontopfunctions = false;

	std::string password = "";
	bool enteringpassword = false;
	HackeableObject* passwordHO = nullptr;
	std::string writtenpassword = "";
	bool enterontop = false;

	std::string tab = "accobjs";

	HackeableObject* parent = nullptr;
	std::vector<HackeableObject*> accessibleObjects;
	std::vector<Content*> files;
	std::vector<HOFunction*> functions;

	Content* currentContent = nullptr;

	EntityMesh* object = nullptr;

	Camera* camera = nullptr; 
	bool camera_active = false;

	void render(float w, float h, float x, float y, bool root);
	void update(float w, float h, float x, float y, bool root);

	static HackeableObject* constructHackeableObjects(const json& jsonfile);
	static void linkHackableObjectsToMeshes(HackeableObject* horoot, Entity* eroot);
	static void linkCamerasToHackableObjects(HackeableObject* horoot, const json& camera_json);

	std::string getValueByName(const std::string& config_name, const std::string& default_val = "");
	static void updateHackableObjectFunctions(HackeableObject* ho, float seconds_elapsed);

};

