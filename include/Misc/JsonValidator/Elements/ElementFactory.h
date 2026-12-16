/**
 * @file ElementFactory.h
 * @brief Factory class for creating Element instances from JSON or existing elements.
 */

#ifndef ELEMENT_FACTORY_H_
#define ELEMENT_FACTORY_H_


#include <nlohmann/json_fwd.hpp>

class Element;


/**
 * @class ElementFactory
 * @ingroup weaver_validation
 * @brief Factory for constructing Element objects.
 *
 * Provides static methods to create new Element instances either from a JSON configuration
 * or by copying an existing Element, optionally producing a null property.
 */
class ElementFactory
{
public:
    /**
     * @brief Creates a new Element instance based on JSON information.
     * @param info JSON object containing the information to configure the Element.
     * @return Pointer to the newly created Element instance.
     *
     * The created Element is dynamically allocated and should be managed appropriately
     * by the caller.
     */
    static Element* createInstance(const nlohmann::json& info);

    /**
     * @brief Creates a new Element instance by copying an existing Element.
     * @param other Reference to the Element to copy.
     * @param nullProperty If true, the created Element will represent a null property.
     * @return Pointer to the newly created Element instance.
     *
     * The created Element is dynamically allocated and should be managed appropriately
     * by the caller.
     */
    static Element* createInstance(const Element& other, const bool nullProperty);
};

#endif /* ELEMENT_FACTORY_H_ */