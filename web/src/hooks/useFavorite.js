import { useSelector, useDispatch } from 'react-redux'
import { toggleFavorite, selectIsFavorite } from '@/store/slices'

export function useFavorite(name) {
  const isFavorite = useSelector(selectIsFavorite(name))
  const dispatch = useDispatch()

  const toggle = () => dispatch(toggleFavorite(name))

  return { isFavorite, toggle }
}
