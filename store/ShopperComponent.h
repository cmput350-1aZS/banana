#pragma once

// Labels an entity as a shopper. It holds no data: ShopperSpawnSystem counts the entities that
// have one, and later systems use it to tell shoppers from employees. Walking is WalkerComponent.
struct ShopperComponent {};
