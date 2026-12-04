// SPDX-License-Identifier: GPL-2.0-only
/*
 * tetris-vk-compat: a libvulkan.so.1 in front of libhybris' Vulkan wrapper (Mali-G615
 * vendor driver, Vulkan 1.3) that adds two device extensions the driver lacks and
 * Minecraft's Vulkan backend requires:
 *
 * - VK_KHR_push_descriptor: push descriptor set layouts become ordinary layouts; each push
 *   allocates a set from pools owned by the command buffer, writes it and binds it. The
 *   pools are reset when the command buffer is begun or reset again (it is not pending
 *   then, so the sets are no longer in use).
 * - VK_EXT/KHR_vertex_attribute_divisor: divisor 1 is plain per-instance input, so the
 *   divisor struct is dropped from pipelines. Other divisors can't be emulated without
 *   changing shaders; they are logged once and rendered as divisor 1.
 *
 * And one fix for libhybris' Wayland window: it hands out the swapchain's buffers and gets
 * one back only when the compositor releases it, which wlroots does once a newer buffer
 * is committed. With the 3 buffers a swapchain of 2 images gets, Minecraft (two frames in
 * flight) holds two, the compositor the third, and the next acquire waits forever. Swapchains
 * get at least TETRIS_VK_MIN_IMAGES (default 4) images.
 *
 * libhybris' libvulkan is not the Khronos loader, so this is a shim library rather than a
 * layer: it dlopen()s the real library and hands out its own functions through
 * vkGetInstanceProcAddr/vkGetDeviceProcAddr. Handles pass through unchanged.
 *
 * TETRIS_VK_REAL overrides the real library's path, TETRIS_VK_DEBUG=1 logs to stderr.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan.h>

#define EXPORT __attribute__((visibility("default")))
#define REAL_LIB "/opt/tetris-hybris-vulkan/lib/libvulkan.so.1"

static bool debug;

static void logmsg(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	fputs("tetris-vk-compat: ", stderr);
	vfprintf(stderr, fmt, ap);
	fputc('\n', stderr);
	va_end(ap);
}

#define DBG(...) do { if (debug) logmsg(__VA_ARGS__); } while (0)

/* --- a small handle map ---------------------------------------------------------- */

#define MAP_BUCKETS 1024

struct map_entry {
	uint64_t key;
	void *val;
	struct map_entry *next;
};

struct map {
	struct map_entry *b[MAP_BUCKETS];
};

static pthread_mutex_t map_lock = PTHREAD_MUTEX_INITIALIZER;

static unsigned int map_hash(uint64_t k)
{
	k ^= k >> 33;
	k *= 0xff51afd7ed558ccdULL;
	k ^= k >> 33;
	return k % MAP_BUCKETS;
}

static void *map_get(struct map *m, uint64_t key)
{
	struct map_entry *e;
	void *v = NULL;

	pthread_mutex_lock(&map_lock);
	for (e = m->b[map_hash(key)]; e; e = e->next)
		if (e->key == key) {
			v = e->val;
			break;
		}
	pthread_mutex_unlock(&map_lock);
	return v;
}

static void map_put(struct map *m, uint64_t key, void *val)
{
	struct map_entry *e = malloc(sizeof(*e));
	unsigned int h = map_hash(key);

	if (!e)
		return;
	e->key = key;
	e->val = val;
	pthread_mutex_lock(&map_lock);
	e->next = m->b[h];
	m->b[h] = e;
	pthread_mutex_unlock(&map_lock);
}

static void *map_del(struct map *m, uint64_t key)
{
	struct map_entry **p, *e;
	void *v = NULL;

	pthread_mutex_lock(&map_lock);
	for (p = &m->b[map_hash(key)]; (e = *p); p = &e->next)
		if (e->key == key) {
			*p = e->next;
			v = e->val;
			free(e);
			break;
		}
	pthread_mutex_unlock(&map_lock);
	return v;
}

#define H(x) ((uint64_t)(uintptr_t)(x))

/* --- the real library -------------------------------------------------------------- */

static PFN_vkGetInstanceProcAddr real_gipa;
static PFN_vkGetDeviceProcAddr real_gdpa;
static pthread_once_t load_once = PTHREAD_ONCE_INIT;

static void load_real(void)
{
	const char *path = getenv("TETRIS_VK_REAL");
	const char *dbg = getenv("TETRIS_VK_DEBUG");
	void *lib;

	debug = dbg && *dbg == '1';
	lib = dlopen(path && *path ? path : REAL_LIB, RTLD_NOW | RTLD_LOCAL);
	if (!lib) {
		logmsg("cannot load %s: %s", path ? path : REAL_LIB, dlerror());
		return;
	}
	real_gipa = (PFN_vkGetInstanceProcAddr)dlsym(lib, "vkGetInstanceProcAddr");
	if (!real_gipa)
		logmsg("no vkGetInstanceProcAddr in the real library");
}

static bool loaded(void)
{
	pthread_once(&load_once, load_real);
	return real_gipa != NULL;
}

/* instance-level functions of the real driver (one driver, so global) */
static struct {
	PFN_vkEnumerateDeviceExtensionProperties EnumerateDeviceExtensionProperties;
	PFN_vkGetPhysicalDeviceFeatures2 GetPhysicalDeviceFeatures2;
	PFN_vkGetPhysicalDeviceProperties2 GetPhysicalDeviceProperties2;
	PFN_vkCreateDevice CreateDevice;
} ri;

/* device-level functions of the real driver, per device */
struct device {
	VkDevice dev;
	PFN_vkDestroyDevice DestroyDevice;
	PFN_vkCreateDescriptorSetLayout CreateDescriptorSetLayout;
	PFN_vkCreatePipelineLayout CreatePipelineLayout;
	PFN_vkDestroyPipelineLayout DestroyPipelineLayout;
	PFN_vkCreateDescriptorUpdateTemplate CreateDescriptorUpdateTemplate;
	PFN_vkDestroyDescriptorUpdateTemplate DestroyDescriptorUpdateTemplate;
	PFN_vkCreateGraphicsPipelines CreateGraphicsPipelines;
	PFN_vkAllocateCommandBuffers AllocateCommandBuffers;
	PFN_vkFreeCommandBuffers FreeCommandBuffers;
	PFN_vkBeginCommandBuffer BeginCommandBuffer;
	PFN_vkResetCommandBuffer ResetCommandBuffer;
	PFN_vkResetCommandPool ResetCommandPool;
	PFN_vkDestroyCommandPool DestroyCommandPool;
	PFN_vkCreateDescriptorPool CreateDescriptorPool;
	PFN_vkDestroyDescriptorPool DestroyDescriptorPool;
	PFN_vkResetDescriptorPool ResetDescriptorPool;
	PFN_vkAllocateDescriptorSets AllocateDescriptorSets;
	PFN_vkUpdateDescriptorSets UpdateDescriptorSets;
	PFN_vkUpdateDescriptorSetWithTemplate UpdateDescriptorSetWithTemplate;
	PFN_vkCmdBindDescriptorSets CmdBindDescriptorSets;
	PFN_vkCreateSwapchainKHR CreateSwapchainKHR;
	PFN_vkAcquireNextImageKHR AcquireNextImageKHR;
	PFN_vkQueuePresentKHR QueuePresentKHR;
};

struct pipeline_layout {
	uint32_t count;
	VkDescriptorSetLayout sets[];
};

struct cmdbuf {
	struct device *d;
	VkCommandPool pool;
	VkDescriptorPool *pools;
	uint32_t npools, cur;
};

static struct map devices, layouts, cmdbufs, templates;
/* vkQueuePresentKHR gets a queue, not a device; one device presents */
static struct device *present_dev;

/* --- pNext helpers ---------------------------------------------------------------- */

/* Unlink the struct of type `type` from a chain; returns it (and its predecessor in
 * *prev) so relink() can put it back after the call down. */
static VkBaseOutStructure *unlink_struct(void *head, VkStructureType type,
					 VkBaseOutStructure **prev)
{
	VkBaseOutStructure *p = head;

	for (; p && p->pNext; p = p->pNext)
		if (p->pNext->sType == type) {
			VkBaseOutStructure *s = p->pNext;

			p->pNext = s->pNext;
			*prev = p;
			return s;
		}
	return NULL;
}

static void relink(VkBaseOutStructure *prev, VkBaseOutStructure *s)
{
	if (s) {
		s->pNext = prev->pNext;
		prev->pNext = s;
	}
}

/* --- instance level ---------------------------------------------------------------- */

static const VkExtensionProperties added_exts[] = {
	{ VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME, 2 },
	{ VK_EXT_VERTEX_ATTRIBUTE_DIVISOR_EXTENSION_NAME, 3 },
	{ VK_KHR_VERTEX_ATTRIBUTE_DIVISOR_EXTENSION_NAME, 1 },
};
#define NUM_ADDED (sizeof(added_exts) / sizeof(added_exts[0]))

static bool is_added_ext(const char *name)
{
	for (size_t i = 0; i < NUM_ADDED; i++)
		if (!strcmp(name, added_exts[i].extensionName))
			return true;
	return false;
}

static VKAPI_ATTR VkResult VKAPI_CALL
c_EnumerateDeviceExtensionProperties(VkPhysicalDevice pd, const char *layer, uint32_t *count,
				     VkExtensionProperties *props)
{
	uint32_t n = 0, cap = props ? *count : 0, i;
	VkExtensionProperties *all;
	VkResult r;

	if (layer)
		return ri.EnumerateDeviceExtensionProperties(pd, layer, count, props);
	r = ri.EnumerateDeviceExtensionProperties(pd, NULL, &n, NULL);
	if (r != VK_SUCCESS)
		return r;
	all = calloc(n + NUM_ADDED, sizeof(*all));
	if (!all)
		return VK_ERROR_OUT_OF_HOST_MEMORY;
	r = ri.EnumerateDeviceExtensionProperties(pd, NULL, &n, all);
	if (r < 0) {
		free(all);
		return r;
	}
	for (size_t a = 0; a < NUM_ADDED; a++) {
		for (i = 0; i < n; i++)
			if (!strcmp(all[i].extensionName, added_exts[a].extensionName))
				break;
		if (i == n)
			all[n++] = added_exts[a];
	}
	if (!props) {
		*count = n;
		r = VK_SUCCESS;
	} else {
		*count = n < cap ? n : cap;
		memcpy(props, all, *count * sizeof(*props));
		r = *count < n ? VK_INCOMPLETE : VK_SUCCESS;
	}
	free(all);
	return r;
}

static VKAPI_ATTR void VKAPI_CALL c_GetPhysicalDeviceFeatures2(VkPhysicalDevice pd,
							       VkPhysicalDeviceFeatures2 *f)
{
	VkBaseOutStructure *prev = NULL;
	VkBaseOutStructure *div = unlink_struct(f,
		VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_ATTRIBUTE_DIVISOR_FEATURES_KHR, &prev);

	ri.GetPhysicalDeviceFeatures2(pd, f);
	if (div) {
		VkPhysicalDeviceVertexAttributeDivisorFeaturesKHR *d = (void *)div;

		relink(prev, div);
		d->vertexAttributeInstanceRateDivisor = VK_TRUE;
		d->vertexAttributeInstanceRateZeroDivisor = VK_FALSE;
	}
}

static VKAPI_ATTR void VKAPI_CALL c_GetPhysicalDeviceProperties2(VkPhysicalDevice pd,
								 VkPhysicalDeviceProperties2 *p)
{
	static const VkStructureType ours[] = {
		VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PUSH_DESCRIPTOR_PROPERTIES_KHR,
		VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_ATTRIBUTE_DIVISOR_PROPERTIES_EXT,
		VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_ATTRIBUTE_DIVISOR_PROPERTIES_KHR,
	};
	VkBaseOutStructure *s[3], *prev[3];

	for (int i = 0; i < 3; i++)
		s[i] = unlink_struct(p, ours[i], &prev[i]);
	ri.GetPhysicalDeviceProperties2(pd, p);
	for (int i = 2; i >= 0; i--)
		relink(prev[i], s[i]);
	if (s[0])
		((VkPhysicalDevicePushDescriptorPropertiesKHR *)s[0])->maxPushDescriptors = 32;
	if (s[1])
		((VkPhysicalDeviceVertexAttributeDivisorPropertiesEXT *)s[1])->maxVertexAttribDivisor =
			UINT32_MAX;
	if (s[2]) {
		VkPhysicalDeviceVertexAttributeDivisorPropertiesKHR *k = (void *)s[2];

		k->maxVertexAttribDivisor = UINT32_MAX;
		k->supportsNonZeroFirstInstance = VK_FALSE;
	}
}

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL c_GetDeviceProcAddr(VkDevice dev,
								     const char *name);

static VKAPI_ATTR VkResult VKAPI_CALL c_CreateDevice(VkPhysicalDevice pd,
						     const VkDeviceCreateInfo *ci,
						     const VkAllocationCallbacks *alloc,
						     VkDevice *out)
{
	VkDeviceCreateInfo c = *ci;
	const char **names = calloc(ci->enabledExtensionCount + 1, sizeof(*names));
	VkBaseOutStructure *prev = NULL, *div;
	struct device *d;
	VkResult r;

	if (!names)
		return VK_ERROR_OUT_OF_HOST_MEMORY;
	c.enabledExtensionCount = 0;
	for (uint32_t i = 0; i < ci->enabledExtensionCount; i++) {
		if (is_added_ext(ci->ppEnabledExtensionNames[i]))
			DBG("emulating %s", ci->ppEnabledExtensionNames[i]);
		else
			names[c.enabledExtensionCount++] = ci->ppEnabledExtensionNames[i];
	}
	c.ppEnabledExtensionNames = names;
	div = unlink_struct(&c, VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_ATTRIBUTE_DIVISOR_FEATURES_KHR,
			    &prev);
	r = ri.CreateDevice(pd, &c, alloc, out);
	relink(prev, div);
	free(names);
	if (r != VK_SUCCESS)
		return r;

	d = calloc(1, sizeof(*d));
	if (!d)
		return VK_ERROR_OUT_OF_HOST_MEMORY;
	d->dev = *out;
#define GET(x) d->x = (PFN_vk##x)real_gdpa(*out, "vk" #x)
	GET(DestroyDevice);
	GET(CreateDescriptorSetLayout);
	GET(CreatePipelineLayout);
	GET(DestroyPipelineLayout);
	GET(CreateDescriptorUpdateTemplate);
	GET(DestroyDescriptorUpdateTemplate);
	GET(CreateGraphicsPipelines);
	GET(AllocateCommandBuffers);
	GET(FreeCommandBuffers);
	GET(BeginCommandBuffer);
	GET(ResetCommandBuffer);
	GET(ResetCommandPool);
	GET(DestroyCommandPool);
	GET(CreateDescriptorPool);
	GET(DestroyDescriptorPool);
	GET(ResetDescriptorPool);
	GET(AllocateDescriptorSets);
	GET(UpdateDescriptorSets);
	GET(UpdateDescriptorSetWithTemplate);
	GET(CmdBindDescriptorSets);
	GET(CreateSwapchainKHR);
	GET(AcquireNextImageKHR);
	GET(QueuePresentKHR);
#undef GET
	present_dev = d;
	map_put(&devices, H(*out), d);
	DBG("device %p created", (void *)*out);
	return VK_SUCCESS;
}

static VKAPI_ATTR VkResult VKAPI_CALL c_CreateInstance(const VkInstanceCreateInfo *ci,
						       const VkAllocationCallbacks *alloc,
						       VkInstance *out)
{
	PFN_vkCreateInstance create = (PFN_vkCreateInstance)real_gipa(NULL, "vkCreateInstance");
	VkResult r = create(ci, alloc, out);

	if (r != VK_SUCCESS)
		return r;
#define GETI(x, name) ri.x = (void *)real_gipa(*out, name)
	GETI(EnumerateDeviceExtensionProperties, "vkEnumerateDeviceExtensionProperties");
	GETI(GetPhysicalDeviceFeatures2, "vkGetPhysicalDeviceFeatures2");
	if (!ri.GetPhysicalDeviceFeatures2)
		GETI(GetPhysicalDeviceFeatures2, "vkGetPhysicalDeviceFeatures2KHR");
	GETI(GetPhysicalDeviceProperties2, "vkGetPhysicalDeviceProperties2");
	if (!ri.GetPhysicalDeviceProperties2)
		GETI(GetPhysicalDeviceProperties2, "vkGetPhysicalDeviceProperties2KHR");
	GETI(CreateDevice, "vkCreateDevice");
#undef GETI
	real_gdpa = (PFN_vkGetDeviceProcAddr)real_gipa(*out, "vkGetDeviceProcAddr");
	return VK_SUCCESS;
}

/* --- device level ------------------------------------------------------------------- */

static struct device *dev_of(VkDevice dev)
{
	return map_get(&devices, H(dev));
}

static VKAPI_ATTR void VKAPI_CALL c_DestroyDevice(VkDevice dev, const VkAllocationCallbacks *a)
{
	struct device *d = map_del(&devices, H(dev));

	if (d) {
		d->DestroyDevice(dev, a);
		free(d);
	}
}

static VKAPI_ATTR VkResult VKAPI_CALL
c_CreateDescriptorSetLayout(VkDevice dev, const VkDescriptorSetLayoutCreateInfo *ci,
			    const VkAllocationCallbacks *a, VkDescriptorSetLayout *out)
{
	VkDescriptorSetLayoutCreateInfo c = *ci;

	c.flags &= ~VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR;
	return dev_of(dev)->CreateDescriptorSetLayout(dev, &c, a, out);
}

static VKAPI_ATTR VkResult VKAPI_CALL
c_CreatePipelineLayout(VkDevice dev, const VkPipelineLayoutCreateInfo *ci,
		       const VkAllocationCallbacks *a, VkPipelineLayout *out)
{
	VkResult r = dev_of(dev)->CreatePipelineLayout(dev, ci, a, out);
	struct pipeline_layout *l;

	if (r != VK_SUCCESS)
		return r;
	l = malloc(sizeof(*l) + ci->setLayoutCount * sizeof(l->sets[0]));
	if (l) {
		l->count = ci->setLayoutCount;
		memcpy(l->sets, ci->pSetLayouts, ci->setLayoutCount * sizeof(l->sets[0]));
		map_put(&layouts, H(*out), l);
	}
	return r;
}

static VKAPI_ATTR void VKAPI_CALL c_DestroyPipelineLayout(VkDevice dev, VkPipelineLayout pl,
							  const VkAllocationCallbacks *a)
{
	free(map_del(&layouts, H(pl)));
	dev_of(dev)->DestroyPipelineLayout(dev, pl, a);
}

static VkDescriptorSetLayout set_layout(VkPipelineLayout pl, uint32_t set)
{
	struct pipeline_layout *l = map_get(&layouts, H(pl));

	return l && set < l->count ? l->sets[set] : VK_NULL_HANDLE;
}

static VKAPI_ATTR VkResult VKAPI_CALL
c_CreateDescriptorUpdateTemplate(VkDevice dev, const VkDescriptorUpdateTemplateCreateInfo *ci,
				 const VkAllocationCallbacks *a, VkDescriptorUpdateTemplate *out)
{
	VkDescriptorUpdateTemplateCreateInfo c = *ci;
	bool push = c.templateType == VK_DESCRIPTOR_UPDATE_TEMPLATE_TYPE_PUSH_DESCRIPTORS_KHR;
	VkResult r;

	if (push) {
		c.templateType = VK_DESCRIPTOR_UPDATE_TEMPLATE_TYPE_DESCRIPTOR_SET;
		c.descriptorSetLayout = set_layout(ci->pipelineLayout, ci->set);
		if (!c.descriptorSetLayout) {
			logmsg("push template for an unknown pipeline layout");
			return VK_ERROR_INITIALIZATION_FAILED;
		}
	}
	r = dev_of(dev)->CreateDescriptorUpdateTemplate(dev, &c, a, out);
	/* a push template binds where its pipeline bind point says (stored + 1, 0 = none) */
	if (r == VK_SUCCESS && push)
		map_put(&templates, H(*out), (void *)(uintptr_t)(ci->pipelineBindPoint + 1));
	return r;
}

static VKAPI_ATTR void VKAPI_CALL
c_DestroyDescriptorUpdateTemplate(VkDevice dev, VkDescriptorUpdateTemplate t,
				  const VkAllocationCallbacks *a)
{
	map_del(&templates, H(t));
	dev_of(dev)->DestroyDescriptorUpdateTemplate(dev, t, a);
}

static VKAPI_ATTR VkResult VKAPI_CALL
c_CreateGraphicsPipelines(VkDevice dev, VkPipelineCache cache, uint32_t n,
			  const VkGraphicsPipelineCreateInfo *ci, const VkAllocationCallbacks *a,
			  VkPipeline *out)
{
	VkBaseOutStructure **s = calloc(n ? n : 1, sizeof(*s)), **prev = calloc(n ? n : 1,
										 sizeof(*prev));
	static bool warned;
	VkResult r;

	if (!s || !prev) {
		free(s);
		free(prev);
		return VK_ERROR_OUT_OF_HOST_MEMORY;
	}
	for (uint32_t i = 0; i < n; i++) {
		const VkPipelineVertexInputDivisorStateCreateInfoKHR *div;

		if (!ci[i].pVertexInputState)
			continue;
		s[i] = unlink_struct((void *)ci[i].pVertexInputState,
			VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_DIVISOR_STATE_CREATE_INFO_KHR, &prev[i]);
		div = (const void *)s[i];
		for (uint32_t k = 0; div && k < div->vertexBindingDivisorCount; k++)
			if (div->pVertexBindingDivisors[k].divisor != 1 && !warned) {
				warned = true;
				logmsg("vertex divisor %u not supported, using 1",
				       div->pVertexBindingDivisors[k].divisor);
			}
	}
	r = dev_of(dev)->CreateGraphicsPipelines(dev, cache, n, ci, a, out);
	for (uint32_t i = 0; i < n; i++)
		relink(prev[i], s[i]);
	free(s);
	free(prev);
	return r;
}

static VKAPI_ATTR VkResult VKAPI_CALL
c_CreateSwapchainKHR(VkDevice dev, const VkSwapchainCreateInfoKHR *ci,
		     const VkAllocationCallbacks *a, VkSwapchainKHR *out)
{
	const char *env = getenv("TETRIS_VK_MIN_IMAGES");
	uint32_t min = env && *env ? (uint32_t)atoi(env) : 4;
	VkSwapchainCreateInfoKHR c = *ci;
	VkResult r;

	if (c.minImageCount < min)
		c.minImageCount = min;
	DBG("creating swapchain %ux%u, old swapchain %p", c.imageExtent.width,
	    c.imageExtent.height, (void *)c.oldSwapchain);
	r = dev_of(dev)->CreateSwapchainKHR(dev, &c, a, out);
	DBG("swapchain %ux%u, %u images (asked %u), present mode %d: %d", c.imageExtent.width,
	    c.imageExtent.height, c.minImageCount, ci->minImageCount, c.presentMode, r);
	if (r != VK_SUCCESS && c.minImageCount != ci->minImageCount)
		r = dev_of(dev)->CreateSwapchainKHR(dev, ci, a, out);
	return r;
}

static unsigned long frames;

static VKAPI_ATTR VkResult VKAPI_CALL
c_AcquireNextImageKHR(VkDevice dev, VkSwapchainKHR sc, uint64_t timeout, VkSemaphore sem,
		      VkFence fence, uint32_t *index)
{
	VkResult r;

	if (debug && frames < 20)
		logmsg("acquire (frame %lu, timeout %llu)", frames, (unsigned long long)timeout);
	r = dev_of(dev)->AcquireNextImageKHR(dev, sc, timeout, sem, fence, index);
	if (debug && frames < 20)
		logmsg("acquired image %u: %d", *index, r);
	return r;
}

static VKAPI_ATTR VkResult VKAPI_CALL c_QueuePresentKHR(VkQueue q, const VkPresentInfoKHR *pi)
{
	VkResult r = present_dev->QueuePresentKHR(q, pi);

	if (debug && frames < 20)
		logmsg("presented image %u: %d", pi->pImageIndices[0], r);
	if (debug && ++frames % 300 == 0)
		logmsg("%lu frames", frames);
	return r;
}

/* command buffers and their descriptor pools */

static void cmd_reset_pools(struct cmdbuf *c)
{
	for (uint32_t i = 0; i < c->npools; i++)
		c->d->ResetDescriptorPool(c->d->dev, c->pools[i], 0);
	c->cur = 0;
}

static void cmd_free(struct cmdbuf *c)
{
	for (uint32_t i = 0; i < c->npools; i++)
		c->d->DestroyDescriptorPool(c->d->dev, c->pools[i], NULL);
	free(c->pools);
	free(c);
}

static VKAPI_ATTR VkResult VKAPI_CALL
c_AllocateCommandBuffers(VkDevice dev, const VkCommandBufferAllocateInfo *ai, VkCommandBuffer *out)
{
	struct device *d = dev_of(dev);
	VkResult r = d->AllocateCommandBuffers(dev, ai, out);

	if (r != VK_SUCCESS)
		return r;
	for (uint32_t i = 0; i < ai->commandBufferCount; i++) {
		struct cmdbuf *c = calloc(1, sizeof(*c));

		if (!c)
			continue;
		c->d = d;
		c->pool = ai->commandPool;
		map_put(&cmdbufs, H(out[i]), c);
	}
	return r;
}

static VKAPI_ATTR void VKAPI_CALL c_FreeCommandBuffers(VkDevice dev, VkCommandPool pool,
						       uint32_t n, const VkCommandBuffer *cb)
{
	for (uint32_t i = 0; i < n; i++) {
		struct cmdbuf *c = cb[i] ? map_del(&cmdbufs, H(cb[i])) : NULL;

		if (c)
			cmd_free(c);
	}
	dev_of(dev)->FreeCommandBuffers(dev, pool, n, cb);
}

static VKAPI_ATTR VkResult VKAPI_CALL c_BeginCommandBuffer(VkCommandBuffer cb,
							   const VkCommandBufferBeginInfo *bi)
{
	struct cmdbuf *c = map_get(&cmdbufs, H(cb));

	cmd_reset_pools(c);
	return c->d->BeginCommandBuffer(cb, bi);
}

static VKAPI_ATTR VkResult VKAPI_CALL c_ResetCommandBuffer(VkCommandBuffer cb,
							   VkCommandBufferResetFlags f)
{
	struct cmdbuf *c = map_get(&cmdbufs, H(cb));

	cmd_reset_pools(c);
	return c->d->ResetCommandBuffer(cb, f);
}

/* every command buffer of a command pool: walk the map (pools are reset rarely) */
static void for_pool(VkCommandPool pool, bool destroy)
{
	for (int b = 0; b < MAP_BUCKETS; b++) {
		struct map_entry **p, *e;

		pthread_mutex_lock(&map_lock);
		for (p = &cmdbufs.b[b]; (e = *p);) {
			struct cmdbuf *c = e->val;

			if (c->pool != pool) {
				p = &e->next;
				continue;
			}
			if (destroy) {
				*p = e->next;
				free(e);
				pthread_mutex_unlock(&map_lock);
				cmd_free(c);
				pthread_mutex_lock(&map_lock);
			} else {
				cmd_reset_pools(c);
				p = &e->next;
			}
		}
		pthread_mutex_unlock(&map_lock);
	}
}

static VKAPI_ATTR VkResult VKAPI_CALL c_ResetCommandPool(VkDevice dev, VkCommandPool pool,
							 VkCommandPoolResetFlags f)
{
	for_pool(pool, false);
	return dev_of(dev)->ResetCommandPool(dev, pool, f);
}

static VKAPI_ATTR void VKAPI_CALL c_DestroyCommandPool(VkDevice dev, VkCommandPool pool,
						       const VkAllocationCallbacks *a)
{
	if (pool)
		for_pool(pool, true);
	dev_of(dev)->DestroyCommandPool(dev, pool, a);
}

static VkDescriptorPool new_pool(struct device *d)
{
	static const VkDescriptorType types[] = {
		VK_DESCRIPTOR_TYPE_SAMPLER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
		VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
		VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER,
		VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
		VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT,
	};
	VkDescriptorPoolSize sizes[sizeof(types) / sizeof(types[0])];
	VkDescriptorPoolCreateInfo ci = {
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
		.maxSets = 256,
		.poolSizeCount = sizeof(sizes) / sizeof(sizes[0]),
		.pPoolSizes = sizes,
	};
	VkDescriptorPool pool = VK_NULL_HANDLE;

	for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); i++) {
		sizes[i].type = types[i];
		sizes[i].descriptorCount = 1024;
	}
	if (d->CreateDescriptorPool(d->dev, &ci, NULL, &pool) != VK_SUCCESS)
		return VK_NULL_HANDLE;
	return pool;
}

static VkDescriptorSet push_set(struct cmdbuf *c, VkDescriptorSetLayout layout)
{
	VkDescriptorSetAllocateInfo ai = {
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
		.descriptorSetCount = 1,
		.pSetLayouts = &layout,
	};
	VkDescriptorSet set;

	for (;;) {
		if (c->cur == c->npools) {
			VkDescriptorPool *p = realloc(c->pools, (c->npools + 1) * sizeof(*p));

			if (!p)
				return VK_NULL_HANDLE;
			c->pools = p;
			p[c->npools] = new_pool(c->d);
			if (!p[c->npools])
				return VK_NULL_HANDLE;
			c->npools++;
			DBG("command buffer %p: %u descriptor pools", (void *)c, c->npools);
		}
		ai.descriptorPool = c->pools[c->cur];
		if (c->d->AllocateDescriptorSets(c->d->dev, &ai, &set) == VK_SUCCESS)
			return set;
		/* pool full: on to the next one */
		c->cur++;
	}
}

static VKAPI_ATTR void VKAPI_CALL
c_CmdPushDescriptorSetKHR(VkCommandBuffer cb, VkPipelineBindPoint bp, VkPipelineLayout pl,
			  uint32_t set, uint32_t n, const VkWriteDescriptorSet *w)
{
	struct cmdbuf *c = map_get(&cmdbufs, H(cb));
	VkWriteDescriptorSet *ws;
	VkDescriptorSet ds;

	if (!c || !(ds = push_set(c, set_layout(pl, set)))) {
		logmsg("push descriptor set failed");
		return;
	}
	ws = malloc(n * sizeof(*ws));
	if (!ws)
		return;
	for (uint32_t i = 0; i < n; i++) {
		ws[i] = w[i];
		ws[i].dstSet = ds;
	}
	c->d->UpdateDescriptorSets(c->d->dev, n, ws, 0, NULL);
	free(ws);
	c->d->CmdBindDescriptorSets(cb, bp, pl, set, 1, &ds, 0, NULL);
}

static VKAPI_ATTR void VKAPI_CALL
c_CmdPushDescriptorSetWithTemplateKHR(VkCommandBuffer cb, VkDescriptorUpdateTemplate t,
				      VkPipelineLayout pl, uint32_t set, const void *data)
{
	struct cmdbuf *c = map_get(&cmdbufs, H(cb));
	uintptr_t bp = (uintptr_t)map_get(&templates, H(t));
	VkDescriptorSet ds;

	if (!c || !bp || !(ds = push_set(c, set_layout(pl, set)))) {
		logmsg("push descriptor set (template) failed");
		return;
	}
	c->d->UpdateDescriptorSetWithTemplate(c->d->dev, ds, t, data);
	c->d->CmdBindDescriptorSets(cb, (VkPipelineBindPoint)(bp - 1), pl, set, 1, &ds, 0, NULL);
}

/* --- proc addr ------------------------------------------------------------------------ */

struct hook {
	const char *name;
	PFN_vkVoidFunction fn;
};

#define HOOK(name, fn) { name, (PFN_vkVoidFunction)fn }

static const struct hook device_hooks[] = {
	HOOK("vkGetDeviceProcAddr", c_GetDeviceProcAddr),
	HOOK("vkDestroyDevice", c_DestroyDevice),
	HOOK("vkCreateDescriptorSetLayout", c_CreateDescriptorSetLayout),
	HOOK("vkCreatePipelineLayout", c_CreatePipelineLayout),
	HOOK("vkDestroyPipelineLayout", c_DestroyPipelineLayout),
	HOOK("vkCreateDescriptorUpdateTemplate", c_CreateDescriptorUpdateTemplate),
	HOOK("vkCreateDescriptorUpdateTemplateKHR", c_CreateDescriptorUpdateTemplate),
	HOOK("vkDestroyDescriptorUpdateTemplate", c_DestroyDescriptorUpdateTemplate),
	HOOK("vkDestroyDescriptorUpdateTemplateKHR", c_DestroyDescriptorUpdateTemplate),
	HOOK("vkCreateGraphicsPipelines", c_CreateGraphicsPipelines),
	HOOK("vkCreateSwapchainKHR", c_CreateSwapchainKHR),
	HOOK("vkAcquireNextImageKHR", c_AcquireNextImageKHR),
	HOOK("vkQueuePresentKHR", c_QueuePresentKHR),
	HOOK("vkAllocateCommandBuffers", c_AllocateCommandBuffers),
	HOOK("vkFreeCommandBuffers", c_FreeCommandBuffers),
	HOOK("vkBeginCommandBuffer", c_BeginCommandBuffer),
	HOOK("vkResetCommandBuffer", c_ResetCommandBuffer),
	HOOK("vkResetCommandPool", c_ResetCommandPool),
	HOOK("vkDestroyCommandPool", c_DestroyCommandPool),
	HOOK("vkCmdPushDescriptorSetKHR", c_CmdPushDescriptorSetKHR),
	HOOK("vkCmdPushDescriptorSetWithTemplateKHR", c_CmdPushDescriptorSetWithTemplateKHR),
};

static const struct hook instance_hooks[] = {
	HOOK("vkCreateInstance", c_CreateInstance),
	HOOK("vkEnumerateDeviceExtensionProperties", c_EnumerateDeviceExtensionProperties),
	HOOK("vkGetPhysicalDeviceFeatures2", c_GetPhysicalDeviceFeatures2),
	HOOK("vkGetPhysicalDeviceFeatures2KHR", c_GetPhysicalDeviceFeatures2),
	HOOK("vkGetPhysicalDeviceProperties2", c_GetPhysicalDeviceProperties2),
	HOOK("vkGetPhysicalDeviceProperties2KHR", c_GetPhysicalDeviceProperties2),
	HOOK("vkCreateDevice", c_CreateDevice),
};

static PFN_vkVoidFunction find_hook(const struct hook *h, size_t n, const char *name)
{
	for (size_t i = 0; i < n; i++)
		if (!strcmp(h[i].name, name))
			return h[i].fn;
	return NULL;
}

#define FIND(table, name) find_hook(table, sizeof(table) / sizeof(table[0]), name)

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL c_GetDeviceProcAddr(VkDevice dev,
								     const char *name)
{
	PFN_vkVoidFunction f = FIND(device_hooks, name);

	return f ? f : real_gdpa(dev, name);
}

EXPORT VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(VkInstance inst,
								       const char *name)
{
	PFN_vkVoidFunction f;

	if (!loaded())
		return NULL;
	if (!strcmp(name, "vkGetInstanceProcAddr"))
		return (PFN_vkVoidFunction)vkGetInstanceProcAddr;
	f = FIND(instance_hooks, name);
	if (f)
		return f;
	if (inst) {
		f = FIND(device_hooks, name);
		if (f)
			return f;
	}
	return real_gipa(inst, name);
}

EXPORT VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetDeviceProcAddr(VkDevice dev,
								     const char *name)
{
	return c_GetDeviceProcAddr(dev, name);
}

/* the global functions, for programs that link against libvulkan directly */

EXPORT VKAPI_ATTR VkResult VKAPI_CALL vkCreateInstance(const VkInstanceCreateInfo *ci,
						       const VkAllocationCallbacks *a,
						       VkInstance *out)
{
	if (!loaded())
		return VK_ERROR_INITIALIZATION_FAILED;
	return c_CreateInstance(ci, a, out);
}

EXPORT VKAPI_ATTR VkResult VKAPI_CALL
vkEnumerateInstanceExtensionProperties(const char *layer, uint32_t *n, VkExtensionProperties *p)
{
	if (!loaded())
		return VK_ERROR_INITIALIZATION_FAILED;
	return ((PFN_vkEnumerateInstanceExtensionProperties)real_gipa(NULL,
		"vkEnumerateInstanceExtensionProperties"))(layer, n, p);
}

EXPORT VKAPI_ATTR VkResult VKAPI_CALL vkEnumerateInstanceLayerProperties(uint32_t *n,
									  VkLayerProperties *p)
{
	if (!loaded())
		return VK_ERROR_INITIALIZATION_FAILED;
	return ((PFN_vkEnumerateInstanceLayerProperties)real_gipa(NULL,
		"vkEnumerateInstanceLayerProperties"))(n, p);
}

EXPORT VKAPI_ATTR VkResult VKAPI_CALL vkEnumerateInstanceVersion(uint32_t *v)
{
	PFN_vkEnumerateInstanceVersion f;

	if (!loaded())
		return VK_ERROR_INITIALIZATION_FAILED;
	f = (PFN_vkEnumerateInstanceVersion)real_gipa(NULL, "vkEnumerateInstanceVersion");
	if (!f) {
		*v = VK_API_VERSION_1_0;
		return VK_SUCCESS;
	}
	return f(v);
}
